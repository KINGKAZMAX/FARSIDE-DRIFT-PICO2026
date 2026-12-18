// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.
// Unity 2022.3 LTS / Unity 6 + PICO Unity OpenXR / PICO Spatial SDK Companion Module
// Matches exact narrative script in docs/02_NARRATIVE_AND_SPACE_MAILBOX_SCRIPT.md

using System;
using System.Collections.Generic;
using System.Text;
using UnityEngine;
using UnityEngine.Events;
using UnityEngine.UI;
#if ENABLE_INPUT_SYSTEM
using UnityEngine.InputSystem;
#endif

namespace FarsideSpatial
{
    public enum FarsideLanguage
    {
        ChineseSimplified = 0,
        EnglishUS = 1
    }

    public enum FarsideMailboxState
    {
        LockedOffline = 0,
        Composing = 1,
        UplinkTransmitting = 2,
        AwaitingEarthReply = 3,
        EarthReplyReady = 4,
        ProtocolCommitted = 5
    }

    /// <summary>
    /// Three canonical Earth Reply endings matching docs/02_NARRATIVE_AND_SPACE_MAILBOX_SCRIPT.md:
    /// OrbitalReturn (Ending A), FarsideWatch (Ending B), DriftBeacon (Ending C).
    /// </summary>
    public enum FarsideEndingId
    {
        None = 0,
        OrbitalReturn = 1,
        FarsideWatch = 2,
        DriftBeacon = 3
    }

    public enum FarsideMailboxStance
    {
        None = 0,
        ReturnPriority = 1, // STANCE_RETURN -> REPLY_A / OrbitalReturn
        FarsideWatch = 2,   // STANCE_STAY   -> REPLY_B / FarsideWatch
        DriftBeacon = 3     // STANCE_DRIFT  -> REPLY_C / DriftBeacon
    }

    public enum FarsidePostscriptId
    {
        Family = 0,  // PS_FAMILY
        Control = 1, // PS_CONTROL
        Future = 2   // PS_FUTURE
    }

    [Serializable]
    public struct FarsideEvidenceArtifact
    {
        public string artifactId;
        public string titleZh;
        public string titleEn;
        public string attachmentSummaryZh;
        public string attachmentSummaryEn;
        public bool loadedInMailbox;
    }

    [Serializable]
    public struct FarsideEarthReplyPacket
    {
        public FarsideEndingId recommendedEnding;
        public string senderZh;
        public string senderEn;
        public string delayBannerZh;
        public string delayBannerEn;
        public string bodyZh;
        public string bodyEn;
        public int evidenceCountSent;
        public FarsidePostscriptId postscriptSent;
    }

    [Serializable]
    public class MailboxStateChangedEvent : UnityEvent<FarsideMailboxState> { }

    [Serializable]
    public class EarthReplyArrivedEvent : UnityEvent<FarsideEarthReplyPacket> { }

    [Serializable]
    public class EndingCommittedEvent : UnityEvent<FarsideEndingId> { }

    /// <summary>
    /// Interactive Space Mailbox state machine with physically grounded T+1.28s Earth-Moon
    /// one-way optical light-delay uplink (2.56s round-trip) and dynamic bilingual assembly
    /// for all 3 Earth Reply endings (OrbitalReturn, FarsideWatch, DriftBeacon).
    /// </summary>
    [DisallowMultipleComponent]
    public class FarsideSpaceMailboxPanel : MonoBehaviour
    {
        public const float EarthMoonOneWayLightDelaySeconds = 1.28f; // 384,400 km / c
        public const float EarthMoonRoundTripLightDelaySeconds = 2.56f;
        private const float MaxSafeDeltaTime = 0.033f;

        [Header("Links & Localization")]
        [SerializeField] private FarsideSpatialOrbitManager orbitManager;
        [SerializeField] private FarsideLanguage language = FarsideLanguage.ChineseSimplified;
        [SerializeField] private bool allowStandaloneComposeWithoutRelays = false;
        [SerializeField] private bool enableDesktopKeyboardShortcuts = true;

        [Header("Light-Delay & Decode Timing")]
        [SerializeField] private float oneWayUplinkDurationSeconds = EarthMoonOneWayLightDelaySeconds;
        [SerializeField] private float earthDecodeAndDownlinkSeconds = 2.56f;

        [Header("Optional uGUI Text Bindings")]
        [SerializeField] private Text headerStatusText;
        [SerializeField] private Text bodyContentText;
        [SerializeField] private Text footerActionHintText;
        [SerializeField] private Image uplinkProgressFill;

        [Header("Events")]
        public MailboxStateChangedEvent onStateChanged = new MailboxStateChangedEvent();
        public EarthReplyArrivedEvent onEarthReplyArrived = new EarthReplyArrivedEvent();
        public EndingCommittedEvent onEndingCommitted = new EndingCommittedEvent();

        private readonly FarsideEvidenceArtifact[] _evidence = new FarsideEvidenceArtifact[3];
        private readonly HashSet<FarsideEndingId> _unlockedEndings = new HashSet<FarsideEndingId>();
        private readonly StringBuilder _sb = new StringBuilder(1024);

        private FarsideMailboxState _state = FarsideMailboxState.LockedOffline;
        private FarsideMailboxStance _selectedStance = FarsideMailboxStance.ReturnPriority;
        private FarsidePostscriptId _selectedPostscript = FarsidePostscriptId.Family;
        private FarsideEndingId _committedEnding = FarsideEndingId.None;
        private FarsideEarthReplyPacket _latestReply;

        private float _phaseTimer;
        private float _totalElapsedLightTime;
        private bool _isPausedBySystem;
        private string _statusNotice = string.Empty;
        private float _statusNoticeTimer;
        private string _cachedDisplayText = string.Empty;

        public FarsideMailboxState CurrentState => _state;
        public FarsideLanguage Language => language;
        public FarsideMailboxStance SelectedStance => _selectedStance;
        public FarsidePostscriptId SelectedPostscript => _selectedPostscript;
        public FarsideEndingId CommittedEnding => _committedEnding;
        public FarsideEarthReplyPacket LatestReply => _latestReply;
        public int UnlockedEndingCount => _unlockedEndings.Count;
        public int LoadedEvidenceCount => CountLoadedEvidence();
        public float UplinkNormalizedProgress => ComputeUplinkNormalizedProgress();
        public string FormattedPanelText => _cachedDisplayText;

        private void Awake()
        {
            InitializeEvidenceCatalog();

            if (orbitManager == null)
            {
                orbitManager = FindAnyObjectByTypeSafe<FarsideSpatialOrbitManager>();
            }
        }

        private void OnEnable()
        {
            if (orbitManager != null)
            {
                orbitManager.onAllRelaysOnline.AddListener(HandleAllRelaysOnline);
            }

            SyncUnlockStateFromRelays();
            RebuildDisplayCache();
        }

        private void OnDisable()
        {
            if (orbitManager != null)
            {
                orbitManager.onAllRelaysOnline.RemoveListener(HandleAllRelaysOnline);
            }
        }

        private void OnApplicationFocus(bool hasFocus)
        {
            _isPausedBySystem = !hasFocus;
        }

        private void OnApplicationPause(bool pauseStatus)
        {
            _isPausedBySystem = pauseStatus;
        }

        private void Update()
        {
            if (_isPausedBySystem)
            {
                return;
            }

            float dt = Mathf.Min(Time.deltaTime, MaxSafeDeltaTime);
            if (dt <= 0f)
            {
                return;
            }

            if (enableDesktopKeyboardShortcuts)
            {
                HandleKeyboardShortcuts();
            }

            if (_statusNoticeTimer > 0f)
            {
                _statusNoticeTimer = Mathf.Max(0f, _statusNoticeTimer - dt);
                if (_statusNoticeTimer <= 0f)
                {
                    _statusNotice = string.Empty;
                }
            }

            SyncUnlockStateFromRelays();
            StepTransmissionTimers(dt);
            RebuildDisplayCache();
            PushToBoundUgui();
        }

        public void SetLanguage(FarsideLanguage targetLanguage)
        {
            language = targetLanguage;
            RebuildDisplayCache();
            PushToBoundUgui();
        }

        public void ToggleLanguage()
        {
            SetLanguage(language == FarsideLanguage.ChineseSimplified
                ? FarsideLanguage.EnglishUS
                : FarsideLanguage.ChineseSimplified);
        }

        public FarsideEvidenceArtifact GetEvidence(int index)
        {
            if (index < 0 || index >= _evidence.Length)
            {
                return default;
            }

            return _evidence[index];
        }

        public void ToggleEvidenceSlot(int index)
        {
            if (_state != FarsideMailboxState.Composing || index < 0 || index >= _evidence.Length)
            {
                return;
            }

            _evidence[index].loadedInMailbox = !_evidence[index].loadedInMailbox;
            RebuildDisplayCache();
        }

        public void SelectStance(FarsideMailboxStance stance)
        {
            if (_state != FarsideMailboxState.Composing && _state != FarsideMailboxState.LockedOffline)
            {
                return;
            }

            _selectedStance = stance;
            RebuildDisplayCache();
        }

        public void CycleStance()
        {
            switch (_selectedStance)
            {
                case FarsideMailboxStance.ReturnPriority:
                    SelectStance(FarsideMailboxStance.FarsideWatch);
                    break;
                case FarsideMailboxStance.FarsideWatch:
                    SelectStance(FarsideMailboxStance.DriftBeacon);
                    break;
                default:
                    SelectStance(FarsideMailboxStance.ReturnPriority);
                    break;
            }
        }

        public void SelectPostscript(FarsidePostscriptId postscript)
        {
            if (_state != FarsideMailboxState.Composing && _state != FarsideMailboxState.LockedOffline)
            {
                return;
            }

            _selectedPostscript = postscript;
            RebuildDisplayCache();
        }

        public void CyclePostscript()
        {
            int next = ((int)_selectedPostscript + 1) % 3;
            SelectPostscript((FarsidePostscriptId)next);
        }

        /// <summary>
        /// Pulls the Space Mailbox physical dispatch lever, beginning the T+1.28s optical uplink.
        /// </summary>
        public bool BeginOpticalUplink()
        {
            if (!IsRelayReadyForUplink())
            {
                SetStatusNotice(language == FarsideLanguage.ChineseSimplified
                    ? "[阻断] 需先完成 3/3 座月背中继校准以开启 L2 光学走廊"
                    : "[BLOCKED] ALIGN 3/3 LUNAR RELAYS TO OPEN L2 OPTICAL CORRIDOR");
                return false;
            }

            if (_state != FarsideMailboxState.Composing)
            {
                return false;
            }

            if (_selectedStance == FarsideMailboxStance.None)
            {
                SetStatusNotice(language == FarsideLanguage.ChineseSimplified
                    ? "[阻断] 请先选择至少一项核心立场再拉闸发射"
                    : "[BLOCKED] SELECT A CORE STANCE BEFORE PULLING LEVER");
                return false;
            }

            _phaseTimer = 0f;
            _totalElapsedLightTime = 0f;
            _committedEnding = FarsideEndingId.None;
            TransitionToState(FarsideMailboxState.UplinkTransmitting);
            return true;
        }

        /// <summary>
        /// Commits one of the 3 final protocols once Earth Reply has arrived.
        /// Preserves full player autonomy (recommended or override protocol) per Section 5.1.
        /// </summary>
        public bool CommitFinalProtocol(FarsideEndingId ending)
        {
            if (_state != FarsideMailboxState.EarthReplyReady || ending == FarsideEndingId.None)
            {
                return false;
            }

            _committedEnding = ending;
            _unlockedEndings.Add(ending);
            TransitionToState(FarsideMailboxState.ProtocolCommitted);
            onEndingCommitted?.Invoke(ending);
            return true;
        }

        /// <summary>
        /// Context-sensitive primary action for XR Trigger / HUD click:
        /// Composing -> Pull Lever (T+1.28s Uplink); EarthReplyReady -> Commit recommended ending;
        /// ProtocolCommitted -> Return to Space Mailbox to replay branches.
        /// </summary>
        public void TriggerPrimaryAction()
        {
            switch (_state)
            {
                case FarsideMailboxState.LockedOffline:
                    if (allowStandaloneComposeWithoutRelays || IsRelayReadyForUplink())
                    {
                        TransitionToState(FarsideMailboxState.Composing);
                    }
                    else
                    {
                        SetStatusNotice(language == FarsideLanguage.ChineseSimplified
                            ? "[离线] 请先校准三座月背中继（或按 1/2/3 对齐中继节点）"
                            : "[OFFLINE] ALIGN ALL 3 RELAYS FIRST TO UNLOCK SPACE MAILBOX");
                    }
                    break;

                case FarsideMailboxState.Composing:
                    BeginOpticalUplink();
                    break;

                case FarsideMailboxState.EarthReplyReady:
                    CommitFinalProtocol(_latestReply.recommendedEnding);
                    break;

                case FarsideMailboxState.ProtocolCommitted:
                    ReturnToMailboxForBranchReplay();
                    break;
            }
        }

        /// <summary>
        /// Returns directly to Act 05 Composing checkpoint while preserving unlocked ending archive (X/3).
        /// </summary>
        public void ReturnToMailboxForBranchReplay()
        {
            _phaseTimer = 0f;
            _totalElapsedLightTime = 0f;
            _committedEnding = FarsideEndingId.None;
            TransitionToState(IsRelayReadyForUplink() ? FarsideMailboxState.Composing : FarsideMailboxState.LockedOffline);
        }

        private void HandleAllRelaysOnline()
        {
            if (_state == FarsideMailboxState.LockedOffline)
            {
                TransitionToState(FarsideMailboxState.Composing);
                SetStatusNotice(language == FarsideLanguage.ChineseSimplified
                    ? "[中继] 三节点网状同步完成 · 太空邮箱已解锁"
                    : "[RELAY] 3-NODE MESH LOCKED · SPACE MAILBOX ONLINE");
            }
        }

        private void SyncUnlockStateFromRelays()
        {
            if (_state == FarsideMailboxState.LockedOffline && IsRelayReadyForUplink())
            {
                TransitionToState(FarsideMailboxState.Composing);
            }
        }

        private bool IsRelayReadyForUplink()
        {
            if (allowStandaloneComposeWithoutRelays || orbitManager == null)
            {
                return true;
            }

            return orbitManager.AllRelaysOnline;
        }

        private void StepTransmissionTimers(float dt)
        {
            if (_state == FarsideMailboxState.UplinkTransmitting)
            {
                _phaseTimer += dt;
                _totalElapsedLightTime += dt;

                if (_phaseTimer >= Mathf.Max(0.1f, oneWayUplinkDurationSeconds))
                {
                    _phaseTimer = 0f;
                    TransitionToState(FarsideMailboxState.AwaitingEarthReply);
                }
            }
            else if (_state == FarsideMailboxState.AwaitingEarthReply)
            {
                _phaseTimer += dt;
                _totalElapsedLightTime += dt;

                if (_phaseTimer >= Mathf.Max(0.2f, earthDecodeAndDownlinkSeconds))
                {
                    _latestReply = AssembleEarthReply(_selectedStance, CountLoadedEvidence(), _selectedPostscript);
                    TransitionToState(FarsideMailboxState.EarthReplyReady);
                    onEarthReplyArrived?.Invoke(_latestReply);
                }
            }
        }

        private void HandleKeyboardShortcuts()
        {
            bool keyL = false;
            bool keyP = false;
            bool keyE = false;
            bool keyEnter = false;
            bool key7 = false;
            bool key8 = false;
            bool key9 = false;
            bool keyTab = false;

#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            if (kb != null)
            {
                keyL = kb.lKey.wasPressedThisFrame;
                keyP = kb.pKey.wasPressedThisFrame;
                keyE = kb.eKey.wasPressedThisFrame;
                keyEnter = kb.enterKey.wasPressedThisFrame || kb.spaceKey.wasPressedThisFrame;
                key7 = kb.digit7Key.wasPressedThisFrame;
                key8 = kb.digit8Key.wasPressedThisFrame;
                key9 = kb.digit9Key.wasPressedThisFrame;
                keyTab = kb.tabKey.wasPressedThisFrame;
            }
#elif ENABLE_LEGACY_INPUT_MANAGER
            keyL = Input.GetKeyDown(KeyCode.L);
            keyP = Input.GetKeyDown(KeyCode.P);
            keyE = Input.GetKeyDown(KeyCode.E);
            keyEnter = Input.GetKeyDown(KeyCode.Return) || Input.GetKeyDown(KeyCode.Space);
            key7 = Input.GetKeyDown(KeyCode.Alpha7);
            key8 = Input.GetKeyDown(KeyCode.Alpha8);
            key9 = Input.GetKeyDown(KeyCode.Alpha9);
            keyTab = Input.GetKeyDown(KeyCode.Tab);
#endif

            if (keyL) ToggleLanguage();
            if (keyP) CyclePostscript();
            if (keyTab) CycleStance();

            if (keyE && _state == FarsideMailboxState.Composing)
            {
                // Sequentially load evidence slots EVD-01 -> EVD-02 -> EVD-03, or clear all once full
                int nextUnloaded = -1;
                for (int i = 0; i < _evidence.Length; i++)
                {
                    if (!_evidence[i].loadedInMailbox)
                    {
                        nextUnloaded = i;
                        break;
                    }
                }

                if (nextUnloaded >= 0)
                {
                    _evidence[nextUnloaded].loadedInMailbox = true;
                }
                else
                {
                    for (int i = 0; i < _evidence.Length; i++)
                    {
                        _evidence[i].loadedInMailbox = false;
                    }
                }
            }

            if (_state == FarsideMailboxState.Composing)
            {
                if (key7) SelectStance(FarsideMailboxStance.ReturnPriority);
                if (key8) SelectStance(FarsideMailboxStance.FarsideWatch);
                if (key9) SelectStance(FarsideMailboxStance.DriftBeacon);
            }
            else if (_state == FarsideMailboxState.EarthReplyReady)
            {
                if (key7) CommitFinalProtocol(FarsideEndingId.OrbitalReturn);
                if (key8) CommitFinalProtocol(FarsideEndingId.FarsideWatch);
                if (key9) CommitFinalProtocol(FarsideEndingId.DriftBeacon);
            }

            if (keyEnter)
            {
                TriggerPrimaryAction();
            }
        }

        private void TransitionToState(FarsideMailboxState nextState)
        {
            if (_state == nextState)
            {
                return;
            }

            _state = nextState;
            RebuildDisplayCache();
            PushToBoundUgui();
            onStateChanged?.Invoke(_state);
        }

        private void SetStatusNotice(string message)
        {
            _statusNotice = message;
            _statusNoticeTimer = 3.5f;
        }

        private float ComputeUplinkNormalizedProgress()
        {
            switch (_state)
            {
                case FarsideMailboxState.UplinkTransmitting:
                    return Mathf.Clamp01(_phaseTimer / Mathf.Max(0.1f, oneWayUplinkDurationSeconds)) * 0.5f;
                case FarsideMailboxState.AwaitingEarthReply:
                    return 0.5f + Mathf.Clamp01(_phaseTimer / Mathf.Max(0.2f, earthDecodeAndDownlinkSeconds)) * 0.5f;
                case FarsideMailboxState.EarthReplyReady:
                case FarsideMailboxState.ProtocolCommitted:
                    return 1f;
                default:
                    return 0f;
            }
        }

        private int CountLoadedEvidence()
        {
            int count = 0;
            for (int i = 0; i < _evidence.Length; i++)
            {
                if (_evidence[i].loadedInMailbox)
                {
                    count++;
                }
            }
            return count;
        }

        private void InitializeEvidenceCatalog()
        {
            // Exact 3 lunar artifacts from docs/02_NARRATIVE_AND_SPACE_MAILBOX_SCRIPT.md Section 3
            _evidence[0] = new FarsideEvidenceArtifact
            {
                artifactId = "EVD-01",
                titleZh = "黑匣子微震频谱磁芯",
                titleEn = "Seismic Black-Box Core",
                attachmentSummaryZh = "[附件 #01] 深层空腔潮汐微震谱 · 确认艾特肯脊具备天然辐射屏蔽地质结构。",
                attachmentSummaryEn = "[ATTACH #01] Deep-cavity tidal seismic profile · Confirms natural radiation-shielded subsurface geology.",
                loadedInMailbox = true
            };

            _evidence[1] = new FarsideEvidenceArtifact
            {
                artifactId = "EVD-02",
                titleZh = "封存气闸舱交接日志",
                titleEn = "Sealed Airlock Handover Log",
                attachmentSummaryZh = "[附件 #02] 前哨站紧急封存交接记录 · 证实撤离窗质量约束与旧中继烧毁成因。",
                attachmentSummaryEn = "[ATTACH #02] Emergency seal handover log · Verifies ascent mass constraint and prior CME relay loss.",
                loadedInMailbox = true
            };

            _evidence[2] = new FarsideEvidenceArtifact
            {
                artifactId = "EVD-03",
                titleZh = "原初太阳风氦晶样本舱",
                titleEn = "Primordial Solar-Wind Helium Capsule",
                attachmentSummaryZh = "[附件 #03] 四十亿年太阳风同位素样本遥测 · 极高科研价值，主动低温锁仅余 72 小时。",
                attachmentSummaryEn = "[ATTACH #03] 4-billion-year solar-wind isotope telemetry · High scientific priority; 72h cryo-power remaining.",
                loadedInMailbox = true
            };
        }

        /// <summary>
        /// Assembles exact bilingual Earth Reply letter from Dr. Zhou Lan (HOME-BASE)
        /// matching docs/02_NARRATIVE_AND_SPACE_MAILBOX_SCRIPT.md Section 5.
        /// </summary>
        public static FarsideEarthReplyPacket AssembleEarthReply(
            FarsideMailboxStance stance,
            int evidenceCount,
            FarsidePostscriptId postscript)
        {
            string addendumZh;
            string addendumEn;
            if (evidenceCount <= 0)
            {
                addendumZh = "注：本次未收到前哨站科学载荷数据包，指挥部仅基于你的飞船遥测做出安全评估。";
                addendumEn = "Note: No outpost scientific payloads received; Flight Dynamics assessed safety purely from lander telemetry.";
            }
            else if (evidenceCount < 3)
            {
                addendumZh = "注：你传回的月面证物已由深空科学组紧急解码，证实艾特肯脊封存记录并非误报，你的徒步搜集挽救了关键一手资料。";
                addendumEn = "Note: Your recovered lunar artifacts have been decoded by Science Ops, confirming Outpost 04's records were no false alarm. Your EVA saved vital primary data.";
            }
            else
            {
                addendumZh = "注：全部三份月面证物——深层熔岩管微震谱、旧班组交接日志与四十亿年太阳风氦晶遥测——已完整入库！科学委员会将此次发现定级为最高优先级，整个测控大厅刚刚为你鼓掌。";
                addendumEn = "Note: All three artifacts—deep lava-tube seismics, handover log, and 4-billion-year helium crystal telemetry—are archived intact! Science Council flagged this Priority-One; the whole control floor just broke into applause.";
            }

            string psEchoZh;
            string psEchoEn;
            switch (postscript)
            {
                case FarsidePostscriptId.Control:
                    psEchoZh = "「顺便说一句——刚才那次手动着陆的遥测我看了，完美及格，算你赢了。」";
                    psEchoEn = "\"By the way—I checked your manual touchdown telemetry. Passed with flying colors. You win.\"";
                    break;
                case FarsidePostscriptId.Future:
                    psEchoZh = "「你留给后来者的那句话，我们已刻进艾特肯脊永久航行日志的第一页。」";
                    psEchoEn = "\"Those words you left for the next traveler? We etched them onto page one of Outpost 04's permanent log.\"";
                    break;
                default:
                    psEchoZh = "「另外，你家里人托我转告：客厅窗台那盏灯，他们今天晚上不会关。」";
                    psEchoEn = "\"Also, your family asked me to tell you: they're leaving that living-room sill lamp on all night.\"";
                    break;
            }

            FarsideEarthReplyPacket packet = new FarsideEarthReplyPacket
            {
                evidenceCountSent = evidenceCount,
                postscriptSent = postscript,
                delayBannerZh = "通信延迟：T+1.28s 单程光行时（2.56s 往返）+ 地面人工解算",
                delayBannerEn = "LIGHT DELAY: T+1.28s ONE-WAY (2.56s RTT) + FLIGHT DYNAMICS REVIEW"
            };

            switch (stance)
            {
                case FarsideMailboxStance.FarsideWatch:
                    packet.recommendedEnding = FarsideEndingId.FarsideWatch;
                    packet.senderZh = "家园台 · 周岚 & 深空联合任务组 (HOME-BASE // JOINT OPS)";
                    packet.senderEn = "HOME-BASE // DR. ZHOU LAN & JOINT OPS";
                    packet.bodyZh =
                        "「月背一号，你在电文里的坚持让整个测控厅沉默了足足一分钟。主堆冷却回路完好，只要你手动接通越冬核电微网，艾特肯脊就能保住全部冷凝样本并维持十八个月宜居加压与对地通信。\n" +
                        addendumZh + "\n" +
                        "补给飞船『嫦娥-拾遗号』已提前排入六周后的地月转移窗口。如果你确认留下，你就是人类历史上第一位在月球背面独自点亮过冬灯火的守望者。\n" +
                        psEchoZh + " —— 别关掉太空邮箱。从今天起，地球每天都会给你写信。」";
                    packet.bodyEn =
                        "\"Farside-1, your resolve left the entire control hall silent for a full minute. The primary reactor cooling loop is intact—engage the winter-over microgrid and Aitken-Ridge will preserve every cryo-core for eighteen months.\n" +
                        addendumEn + "\n" +
                        "Relief mission 'Pathfinder-Reliever' is moved up to a six-week trans-lunar window. If you choose to stay, you become the first human to keep a winter light burning alone on the lunar farside.\n" +
                        psEchoEn + " — Keep the Space Mailbox open. Starting tonight, Earth will write to you every single day.\"";
                    break;

                case FarsideMailboxStance.DriftBeacon:
                    packet.recommendedEnding = FarsideEndingId.DriftBeacon;
                    packet.senderZh = "家园台 · 周岚 (HOME-BASE // ZHOU LAN)";
                    packet.senderEn = "HOME-BASE // DR. ZHOU LAN";
                    packet.bodyZh =
                        "「林，我本来想直接否决你的方案——这太冒险了。但轨道力学组跑完了三轮蒙特卡洛验算，你是对的：将证物转移舱以高椭圆轨弹射回地球，让暮光四号切入 400 公里近月极轨低功耗滑行，每两小时绕出月背阴影一次。\n" +
                        addendumZh + "\n" +
                        "远轨道救援驳船已在月球门户站加注完毕，只需四十八小时就能与你的漂流轨道交会。这四十八小时里，你会是月球上空最安静也最明亮的一颗人造星辰。\n" +
                        psEchoZh + " —— 保持信标长鸣，我们正在来接你的路上。」";
                    packet.bodyEn =
                        "\"Lin, I almost vetoed your proposal—it's audacious. Yet Flight Dynamics ran three Monte Carlo sweeps, and the math backs you: sling the evidence pod onto an Earth-return arc while Dusk-4 enters a 400 km polar drift, clearing farside blackout every two hours.\n" +
                        addendumEn + "\n" +
                        "The orbital rescue tug is fueling at Lunar Gateway now; it will rendezvous in forty-eight hours. Until then, you'll be the quietest, brightest human star circling the Moon.\n" +
                        psEchoEn + " — Keep your beacon singing. We are already on our way to bring you in.\"";
                    break;

                default:
                    packet.recommendedEnding = FarsideEndingId.OrbitalReturn;
                    packet.senderZh = "家园台 · 周岚 (HOME-BASE // ZHOU LAN)";
                    packet.senderEn = "HOME-BASE // DR. ZHOU LAN";
                    packet.bodyZh =
                        "「月背一号，收到你的来信。听着——没有人比你的生命更重要。轨道动力学组已将应急返航曲线写入中控窗：抛弃外部科学挂架与配重，暮光四号剩余推进剂足够冲出艾特肯重力井切入安全对接轨。\n" +
                        addendumZh + "\n" +
                        "返航窗口将在九十秒后打开。一旦升空越过晨昏线，地球就会重新出现在你的正前方，我们会一路牵引你回来。\n" +
                        psEchoZh + " —— 回家吧，林。家园台一直在频率上等你。」";
                    packet.bodyEn =
                        "\"Farside-1, we have your letter. Listen closely—nothing out there outweighs bringing you home. Flight Dynamics uploaded an emergency ascent curve: jettison exterior cargo racks, and Dusk-4 holds enough propellant to clear Aitken's gravity well.\n" +
                        addendumEn + "\n" +
                        "Your ascent window opens in ninety seconds. Once you climb past the terminator, Earth will rise dead ahead, and we will guide you every meter back.\n" +
                        psEchoEn + " — Come home, Lin. Home-Base is holding your frequency.\"";
                    break;
            }

            return packet;
        }

        private void RebuildDisplayCache()
        {
            bool zh = language == FarsideLanguage.ChineseSimplified;
            _sb.Clear();

            _sb.AppendLine(zh
                ? "太空邮箱 · 艾特肯脊四号光学上行终端"
                : "SPACE MAILBOX · OUTPOST 04 OPTICAL UPLINK");
            _sb.AppendLine(zh
                ? "路径: 月背四号站 -> 拉格朗日 L2 -> 地球家园台"
                : "ROUTE: OUTPOST-04 -> LAGRANGE L2 -> HOME-BASE");
            _sb.AppendLine("----------------------------------------");

            switch (_state)
            {
                case FarsideMailboxState.LockedOffline:
                    int online = orbitManager != null ? orbitManager.OnlineRelayCount : 0;
                    _sb.AppendLine(zh
                        ? $"[链路锁定] 光学上行待机 · 中继同步 {online}/3"
                        : $"[LINK LOCKED] OPTICAL UPLINK STANDBY · RELAYS {online}/3");
                    _sb.AppendLine(zh
                        ? "请先在中心面板或 3D 月球仪校准 Alpha / Beta / Gamma 三座中继。"
                        : "Align Alpha / Beta / Gamma relays via Center HUD or 3D Globe to unlock.");
                    break;

                case FarsideMailboxState.Composing:
                    _sb.AppendLine(zh
                        ? $"01 / 证物装载槽（已挂载 {CountLoadedEvidence()}/3）"
                        : $"01 / EVIDENCE SLOTS ({CountLoadedEvidence()}/3 LOADED)");
                    for (int i = 0; i < _evidence.Length; i++)
                    {
                        string mark = _evidence[i].loadedInMailbox ? "[X]" : "[ ]";
                        _sb.AppendLine($"  {mark} {_evidence[i].artifactId} {(zh ? _evidence[i].titleZh : _evidence[i].titleEn)}");
                    }

                    _sb.AppendLine(zh ? "02 / 核心立场 [Tab / 7-9]:" : "02 / CORE STANCE [Tab / 7-9]:");
                    _sb.AppendLine("  " + GetStanceLabel(_selectedStance, zh));
                    _sb.AppendLine(zh ? "03 / 私人附言 [P]:" : "03 / PERSONAL POSTSCRIPT [P]:");
                    _sb.AppendLine("  " + GetPostscriptPreview(_selectedPostscript, zh));
                    _sb.AppendLine(zh
                        ? "04 / 校验完毕 · 拉闸或按 [Space/Trigger] 发射 (T+1.28s)"
                        : "04 / CHECKSUM OK · PULL LEVER / [Space/Trigger] TO DISPATCH (T+1.28s)");
                    break;

                case FarsideMailboxState.UplinkTransmitting:
                    _sb.AppendLine(zh
                        ? $"窄带激光上行中…… T+{_totalElapsedLightTime:0.00}s / 1.28s"
                        : $"NARROWBAND OPTICAL TX... T+{_totalElapsedLightTime:0.00}s / 1.28s");
                    _sb.AppendLine(zh
                        ? "光学脉冲已离站 · 正在经由拉格朗日 L2 中继折射飞往地球（384,400 KM）"
                        : "Optical burst away · Refracting via Lagrange L2 toward Earth (384,400 KM)");
                    break;

                case FarsideMailboxState.AwaitingEarthReply:
                    _sb.AppendLine(zh
                        ? $"电文已跨越月背 · 等待来自 384,400 KM 外的回音 (T+{_totalElapsedLightTime:0.00}s)"
                        : $"PACKET CLEARED FARSIDE · AWAITING EARTH ECHO (T+{_totalElapsedLightTime:0.00}s)");
                    _sb.AppendLine(zh
                        ? "VESTA-7: 电波往返地月只要 2.56 秒，但在深空等待回应总是更久……"
                        : "VESTA-7: Light crosses Earth-Moon in 2.56s, yet waiting for a human voice feels longer...");
                    break;

                case FarsideMailboxState.EarthReplyReady:
                    _sb.AppendLine(zh ? _latestReply.senderZh : _latestReply.senderEn);
                    _sb.AppendLine(zh ? _latestReply.delayBannerZh : _latestReply.delayBannerEn);
                    _sb.AppendLine();
                    _sb.AppendLine(zh ? _latestReply.bodyZh : _latestReply.bodyEn);
                    _sb.AppendLine();
                    _sb.AppendLine(zh
                        ? $"[最终协议] 推荐: {GetEndingLabel(_latestReply.recommendedEnding, true)} | [7]返航 [8]守望 [9]信标"
                        : $"[FINAL PROTOCOL] REC: {GetEndingLabel(_latestReply.recommendedEnding, false)} | [7]Return [8]Watch [9]Drift");
                    break;

                case FarsideMailboxState.ProtocolCommitted:
                    _sb.AppendLine(zh
                        ? $"任务归档 · SELENE-09 | 达成结局: {GetEndingLabel(_committedEnding, true)} ({_unlockedEndings.Count}/3)"
                        : $"MISSION ARCHIVE · SELENE-09 | ENDING: {GetEndingLabel(_committedEnding, false)} ({_unlockedEndings.Count}/3)");
                    _sb.AppendLine();
                    _sb.AppendLine(GetEndingEpilogueCue(_committedEnding, zh));
                    _sb.AppendLine();
                    _sb.AppendLine(zh
                        ? "按 [Space / Trigger] 返回太空邮箱重选回信分支"
                        : "Press [Space / Trigger] to return to Space Mailbox & replay branches");
                    break;
            }

            if (!string.IsNullOrEmpty(_statusNotice))
            {
                _sb.AppendLine();
                _sb.AppendLine(_statusNotice);
            }

            _cachedDisplayText = _sb.ToString();
        }

        private void PushToBoundUgui()
        {
            if (headerStatusText != null)
            {
                headerStatusText.text = language == FarsideLanguage.ChineseSimplified
                    ? $"太空邮箱 · 状态: {_state} · 结局图鉴 {_unlockedEndings.Count}/3"
                    : $"SPACE MAILBOX · {_state} · ARCHIVE {_unlockedEndings.Count}/3";
            }

            if (bodyContentText != null)
            {
                bodyContentText.text = _cachedDisplayText;
            }

            if (footerActionHintText != null)
            {
                footerActionHintText.text = language == FarsideLanguage.ChineseSimplified
                    ? "[L] 中英切换 · [E] 证物 · [Tab] 立场 · [P] 附言 · [Space] 执行"
                    : "[L] ZH/EN · [E] Evidence · [Tab] Stance · [P] Postscript · [Space] Execute";
            }

            if (uplinkProgressFill != null)
            {
                uplinkProgressFill.fillAmount = ComputeUplinkNormalizedProgress();
            }
        }

        private static string GetStanceLabel(FarsideMailboxStance stance, bool zh)
        {
            switch (stance)
            {
                case FarsideMailboxStance.ReturnPriority:
                    return zh ? "【A】请求紧急返航窗口 (STANCE_RETURN)" : "[A] REQUEST EMERGENCY RETURN WINDOW (STANCE_RETURN)";
                case FarsideMailboxStance.FarsideWatch:
                    return zh ? "【B】申请启动越冬留守协议 (STANCE_STAY)" : "[B] REQUEST FARSIDE WINTER-OVER WATCH (STANCE_STAY)";
                case FarsideMailboxStance.DriftBeacon:
                    return zh ? "【C】启动自主漂流信标方案 (STANCE_DRIFT)" : "[C] PROPOSE AUTONOMOUS DRIFT BEACON (STANCE_DRIFT)";
                default:
                    return zh ? "未选择立场" : "NONE SELECTED";
            }
        }

        private static string GetPostscriptPreview(FarsidePostscriptId ps, bool zh)
        {
            switch (ps)
            {
                case FarsidePostscriptId.Control:
                    return zh
                        ? "致周岚与家园台：「垂直速度压在三米以内——算我及格了吧？」"
                        : "To Dr. Zhou: \"Nailed sink rate under 3 m/s—do I finally pass?\"";
                case FarsidePostscriptId.Future:
                    return zh
                        ? "致后来者：「三座中继已校好，别怕月背的安静。」"
                        : "To Next Visitor: \"Relays aligned—don't fear the farside silence.\"";
                default:
                    return zh
                        ? "致家人：「等我穿过阴影区，第一眼就找那颗蓝色的星。」"
                        : "To Family: \"Once I clear the shadow, I'll look for that pale blue dot first.\"";
            }
        }

        private static string GetEndingLabel(FarsideEndingId ending, bool zh)
        {
            switch (ending)
            {
                case FarsideEndingId.OrbitalReturn:
                    return zh ? "结局 A · 轨道返航 (OrbitalReturn)" : "Ending A · OrbitalReturn";
                case FarsideEndingId.FarsideWatch:
                    return zh ? "结局 B · 月背守望 (FarsideWatch)" : "Ending B · FarsideWatch";
                case FarsideEndingId.DriftBeacon:
                    return zh ? "结局 C · 漂流信标 (DriftBeacon)" : "Ending C · DriftBeacon";
                default:
                    return zh ? "待定" : "Pending";
            }
        }

        private static string GetEndingEpilogueCue(FarsideEndingId ending, bool zh)
        {
            switch (ending)
            {
                case FarsideEndingId.OrbitalReturn:
                    return zh
                        ? "PROTOCOL A: ASCENT BURN 已执行。\nVESTA-7: 地球直连已恢复。目标：回家。"
                        : "PROTOCOL A: ASCENT BURN ENGAGED.\nVESTA-7: Direct Earth link restored. Destination: Home.";
                case FarsideEndingId.FarsideWatch:
                    return zh
                        ? "PROTOCOL B: WINTER-OVER GRID 已并网。\nVESTA-7: 太空邮箱已设为永久守候信道。下一班地球来信将于六小时后抵达。"
                        : "PROTOCOL B: WINTER-OVER GRID ONLINE.\nVESTA-7: Space Mailbox set to permanent watch channel. Next dispatch in six hours.";
                case FarsideEndingId.DriftBeacon:
                    return zh
                        ? "PROTOCOL C: BEACON SLINGSHOT 已入轨 400km 近月极轨。\nVESTA-7: 漂流信标持续播发中……距离轨道救援交会：47:59:00。"
                        : "PROTOCOL C: BEACON SLINGSHOT IN 400 KM POLAR DRIFT.\nVESTA-7: Drift beacon transmitting... Time to orbital rescue capture: 47:59:00.";
                default:
                    return string.Empty;
            }
        }

        private static T FindAnyObjectByTypeSafe<T>() where T : UnityEngine.Object
        {
#if UNITY_2023_1_OR_NEWER
            return FindAnyObjectByType<T>();
#else
            return FindObjectOfType<T>();
#endif
        }
    }
}
