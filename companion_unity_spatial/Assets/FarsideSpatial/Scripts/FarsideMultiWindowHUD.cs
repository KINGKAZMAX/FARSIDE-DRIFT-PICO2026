// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.
// Unity 2022.3 LTS / Unity 6 + PICO Unity OpenXR / PICO Spatial SDK Companion Module
// 3-Panel Spatial Multi-Window HUD (1.4m Ergonomic Stereo Arc + Gaze/Controller Focus + Horizon Lock)

using System;
using System.Text;
using UnityEngine;
using UnityEngine.Events;
using UnityEngine.UI;
using UnityEngine.XR;
#if ENABLE_INPUT_SYSTEM
using UnityEngine.InputSystem;
#endif
using XRInputDevice = UnityEngine.XR.InputDevice;
using XRCommonUsages = UnityEngine.XR.CommonUsages;

namespace FarsideSpatial
{
    public enum FarsideHudPanelSlot
    {
        None = -1,
        OrbitalTelemetry = 0, // Window L (-34 deg)
        RelayStatus = 1,      // Window C (0 deg)
        SpaceMailbox = 2      // Window R (+34 deg)
    }

    [Serializable]
    public class HudPanelFocusChangedEvent : UnityEvent<FarsideHudPanelSlot> { }

    /// <summary>
    /// Positions and manages the 3 floating spatial cockpit/mission-control windows
    /// (Orbital Telemetry / Relay Status / Space Mailbox) along an ergonomic 1.4m stereo arc
    /// with VR comfort horizon lock (zero roll, damped lazy-follow yaw deadzone),
    /// OpenXR controller + gaze + mouse raycast focus, and Focus Mode side-panel folding.
    /// </summary>
    [DisallowMultipleComponent]
    public class FarsideMultiWindowHUD : MonoBehaviour
    {
        private const float MaxSafeDeltaTime = 0.033f;

        [Header("Core References")]
        [SerializeField] private Camera xrCamera;
        [SerializeField] private FarsideSpatialOrbitManager orbitManager;
        [SerializeField] private FarsideSpaceMailboxPanel mailboxPanel;
        [SerializeField] private Transform leftControllerRayOrigin;
        [SerializeField] private Transform rightControllerRayOrigin;

        [Header("Ergonomic 1.4m Stereo Arc Layout")]
        [SerializeField] private float fullSpaceArcRadiusMeters = 1.40f;
        [SerializeField] private float sharedSpaceArcRadiusMeters = 1.28f;
        [SerializeField] private float fullSpaceWingYawDeg = 34f;
        [SerializeField] private float sharedSpaceWingYawDeg = 27f;
        [SerializeField] private float centerPanelVerticalOffset = -0.14f;
        [SerializeField] private float wingPanelVerticalOffset = -0.05f;
        [SerializeField] private float panelScaleFullSpace = 1.0f;
        [SerializeField] private float panelScaleSharedSpace = 0.86f;

        [Header("VR Comfort Horizon Lock")]
        [SerializeField] private bool horizonLockEnabled = true;
        [SerializeField] private float yawDeadzoneDeg = 22f;
        [SerializeField] private float yawSmoothTimeSeconds = 0.35f;
        [SerializeField] private float positionSmoothRate = 4.5f;
        [SerializeField] private float maxFollowPitchDeg = 8f;

        [Header("Gaze & Controller Raycast Focus")]
        [SerializeField] private float maxRaycastDistance = 4.5f;
        [SerializeField] private float focusForwardLiftMeters = 0.042f;
        [SerializeField] private float focusScaleMultiplier = 1.045f;
        [SerializeField] private float focusTransitionSpeed = 10f;
        [SerializeField] private Color idleBorderColor = new Color(0.22f, 0.56f, 0.78f, 0.70f);
        [SerializeField] private Color focusedBorderColor = new Color(0.22f, 0.85f, 1.0f, 1.0f);
        [SerializeField] private Color alertBorderColor = new Color(0.96f, 0.62f, 0.04f, 1.0f);
        [SerializeField] private Color panelBackdropColor = new Color(0.043f, 0.067f, 0.094f, 0.86f); // #0B1118 @ 86%

        [Header("Optional Pre-Wired Panel Transforms")]
        [SerializeField] private Transform orbitalTelemetryPanelRoot;
        [SerializeField] private Transform relayStatusPanelRoot;
        [SerializeField] private Transform spaceMailboxPanelRoot;
        [SerializeField] private bool autoCreateFallbackSpatialCanvases = true;

        [Header("Events")]
        public HudPanelFocusChangedEvent onPanelFocusChanged = new HudPanelFocusChangedEvent();

        private readonly Transform[] _panelRoots = new Transform[3];
        private readonly BoxCollider[] _panelColliders = new BoxCollider[3];
        private readonly Image[] _panelBorderImages = new Image[3];
        private readonly Text[] _panelBodyTexts = new Text[3];
        private readonly float[] _panelFocusWeight = new float[3];
        private readonly StringBuilder _sb = new StringBuilder(512);

        private Transform _hudArcPivot;
        private FarsideHudPanelSlot _focusedPanel = FarsideHudPanelSlot.None;
        private bool _focusModeFolded;
        private bool _isPausedBySystem;
        private float _lockedYawDeg;
        private float _yawVelocity;
        private Vector3 _smoothedAnchorPos;
        private bool _anchorInitialized;
        private bool _lastRightTriggerPressed;
        private bool _lastLeftSecondaryPressed;

        public FarsideHudPanelSlot FocusedPanel => _focusedPanel;
        public bool IsFocusModeFolded => _focusModeFolded;
        public bool HorizonLockEnabled => horizonLockEnabled;

        private void Awake()
        {
            if (xrCamera == null)
            {
                xrCamera = Camera.main;
            }

            if (orbitManager == null)
            {
                orbitManager = FindAnyObjectByTypeSafe<FarsideSpatialOrbitManager>();
            }

            if (mailboxPanel == null)
            {
                mailboxPanel = FindAnyObjectByTypeSafe<FarsideSpaceMailboxPanel>();
            }

            SetupHudPivotAndPanels();
            RecenterHorizonImmediate();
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

            HandleUtilityInputs();
            UpdateHorizonLockedPivot(dt);
            UpdateRaycastFocusAndSelect();
            ArrangePanelsOnStereoArc(dt);
            RefreshPanelTelemetryText();
        }

        public void ToggleFocusMode()
        {
            _focusModeFolded = !_focusModeFolded;
        }

        public void SetHorizonLock(bool enabled)
        {
            horizonLockEnabled = enabled;
            if (enabled)
            {
                RecenterHorizonImmediate();
            }
        }

        /// <summary>
        /// Immediately aligns the 1.4m stereo arc to the viewer's current eye position and yaw,
        /// with strict 0-degree roll for VR vestibular comfort.
        /// </summary>
        public void RecenterHorizonImmediate()
        {
            if (xrCamera == null || _hudArcPivot == null)
            {
                return;
            }

            Vector3 flatForward = Vector3.ProjectOnPlane(xrCamera.transform.forward, Vector3.up);
            if (flatForward.sqrMagnitude < 0.0001f)
            {
                flatForward = Vector3.forward;
            }

            _lockedYawDeg = Mathf.Atan2(flatForward.x, flatForward.z) * Mathf.Rad2Deg;
            _yawVelocity = 0f;
            _smoothedAnchorPos = xrCamera.transform.position;
            _anchorInitialized = true;

            _hudArcPivot.position = _smoothedAnchorPos;
            _hudArcPivot.rotation = Quaternion.Euler(0f, _lockedYawDeg, 0f);
        }

        private void SetupHudPivotAndPanels()
        {
            GameObject pivotObj = new GameObject("FarsideStereoHudArcPivot");
            pivotObj.transform.SetParent(transform, false);
            _hudArcPivot = pivotObj.transform;

            _panelRoots[0] = orbitalTelemetryPanelRoot;
            _panelRoots[1] = relayStatusPanelRoot;
            _panelRoots[2] = spaceMailboxPanelRoot;

            string[] titles =
            {
                "WINDOW L // ORBITAL TELEMETRY",
                "WINDOW C // RELAY MESH STATUS",
                "WINDOW R // SPACE MAILBOX"
            };

            Vector2[] panelSizesMeters =
            {
                new Vector2(0.56f, 0.38f),
                new Vector2(0.64f, 0.40f),
                new Vector2(0.58f, 0.42f)
            };

            for (int i = 0; i < 3; i++)
            {
                if (_panelRoots[i] == null && autoCreateFallbackSpatialCanvases)
                {
                    _panelRoots[i] = CreateFallbackSpatialPanel(
                        titles[i],
                        panelSizesMeters[i],
                        out _panelBorderImages[i],
                        out _panelBodyTexts[i],
                        out _panelColliders[i]);
                }
                else if (_panelRoots[i] != null)
                {
                    _panelRoots[i].SetParent(_hudArcPivot, false);
                    _panelColliders[i] = _panelRoots[i].GetComponent<BoxCollider>();
                    if (_panelColliders[i] == null)
                    {
                        BoxCollider col = _panelRoots[i].gameObject.AddComponent<BoxCollider>();
                        col.size = new Vector3(panelSizesMeters[i].x, panelSizesMeters[i].y, 0.02f);
                        _panelColliders[i] = col;
                    }
                }
            }
        }

        private Transform CreateFallbackSpatialPanel(
            string headerTitle,
            Vector2 sizeMeters,
            out Image borderImage,
            out Text bodyText,
            out BoxCollider colliderOut)
        {
            GameObject panelObj = new GameObject(headerTitle);
            panelObj.transform.SetParent(_hudArcPivot, false);

            Canvas canvas = panelObj.AddComponent<Canvas>();
            canvas.renderMode = RenderMode.WorldSpace;
            canvas.worldCamera = xrCamera;

            CanvasScaler scaler = panelObj.AddComponent<CanvasScaler>();
            scaler.dynamicPixelsPerUnit = 20f;
            panelObj.AddComponent<GraphicRaycaster>();

            RectTransform rt = panelObj.GetComponent<RectTransform>();
            const float pixelsPerMeter = 1000f;
            rt.sizeDelta = sizeMeters * pixelsPerMeter;
            rt.localScale = Vector3.one / pixelsPerMeter;

            // Outer glowing border frame
            borderImage = panelObj.AddComponent<Image>();
            borderImage.color = idleBorderColor;

            // Inner dark semi-transparent panel surface (#0B1118 @ 86% per Game Design Bible)
            GameObject bgObj = new GameObject("InnerBackdrop");
            bgObj.transform.SetParent(panelObj.transform, false);
            RectTransform bgRt = bgObj.AddComponent<RectTransform>();
            bgRt.anchorMin = Vector2.zero;
            bgRt.anchorMax = Vector2.one;
            bgRt.offsetMin = new Vector2(4f, 4f);
            bgRt.offsetMax = new Vector2(-4f, -4f);
            Image bgImg = bgObj.AddComponent<Image>();
            bgImg.color = panelBackdropColor;

            Font safeFont = GetSafeBuiltinFont();

            // Header bar text
            GameObject hdrObj = new GameObject("HeaderText");
            hdrObj.transform.SetParent(bgObj.transform, false);
            RectTransform hdrRt = hdrObj.AddComponent<RectTransform>();
            hdrRt.anchorMin = new Vector2(0f, 0.84f);
            hdrRt.anchorMax = new Vector2(1f, 1f);
            hdrRt.offsetMin = new Vector2(18f, 4f);
            hdrRt.offsetMax = new Vector2(-18f, -6f);
            Text hdrText = hdrObj.AddComponent<Text>();
            hdrText.font = safeFont;
            hdrText.fontSize = 24;
            hdrText.fontStyle = FontStyle.Bold;
            hdrText.color = new Color(0.56f, 0.88f, 1f, 1f);
            hdrText.alignment = TextAnchor.MiddleLeft;
            hdrText.text = headerTitle;

            // Body telemetry text
            GameObject bodyObj = new GameObject("BodyText");
            bodyObj.transform.SetParent(bgObj.transform, false);
            RectTransform bodyRt = bodyObj.AddComponent<RectTransform>();
            bodyRt.anchorMin = new Vector2(0f, 0.04f);
            bodyRt.anchorMax = new Vector2(1f, 0.83f);
            bodyRt.offsetMin = new Vector2(18f, 8f);
            bodyRt.offsetMax = new Vector2(-18f, -4f);
            bodyText = bodyObj.AddComponent<Text>();
            bodyText.font = safeFont;
            bodyText.fontSize = 18;
            bodyText.lineSpacing = 1.16f;
            bodyText.color = new Color(0.91f, 0.95f, 0.98f, 1f);
            bodyText.alignment = TextAnchor.UpperLeft;
            bodyText.horizontalOverflow = HorizontalWrapMode.Wrap;
            bodyText.verticalOverflow = VerticalWrapMode.Truncate;

            // BoxCollider in local canvas pixel coordinates so world-space raycasts hit cleanly
            colliderOut = panelObj.AddComponent<BoxCollider>();
            colliderOut.size = new Vector3(sizeMeters.x * pixelsPerMeter, sizeMeters.y * pixelsPerMeter, 20f);
            colliderOut.center = Vector3.zero;

            return panelObj.transform;
        }

        private void HandleUtilityInputs()
        {
            bool recenterPressed = false;
            bool focusTogglePressed = false;

#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            if (kb != null)
            {
                recenterPressed = kb.cKey.wasPressedThisFrame;
                focusTogglePressed = kb.hKey.wasPressedThisFrame;
            }
#elif ENABLE_LEGACY_INPUT_MANAGER
            recenterPressed = Input.GetKeyDown(KeyCode.C);
            focusTogglePressed = Input.GetKeyDown(KeyCode.H);
#endif

            // Left controller Y button toggles Focus Mode (matching docs/01_GAME_DESIGN_BIBLE.md)
            XRInputDevice leftHand = InputDevices.GetDeviceAtXRNode(XRNode.LeftHand);
            if (leftHand.isValid && leftHand.TryGetFeatureValue(XRCommonUsages.secondaryButton, out bool yPressed))
            {
                if (yPressed && !_lastLeftSecondaryPressed)
                {
                    focusTogglePressed = true;
                }
                _lastLeftSecondaryPressed = yPressed;
            }
            else
            {
                _lastLeftSecondaryPressed = false;
            }

            if (recenterPressed)
            {
                RecenterHorizonImmediate();
            }

            if (focusTogglePressed)
            {
                ToggleFocusMode();
            }
        }

        private void UpdateHorizonLockedPivot(float dt)
        {
            if (xrCamera == null || _hudArcPivot == null)
            {
                return;
            }

            if (!_anchorInitialized)
            {
                RecenterHorizonImmediate();
                return;
            }

            Vector3 camPos = xrCamera.transform.position;
            _smoothedAnchorPos = Vector3.Lerp(_smoothedAnchorPos, camPos, Mathf.Clamp01(positionSmoothRate * dt));
            _hudArcPivot.position = _smoothedAnchorPos;

            Vector3 flatForward = Vector3.ProjectOnPlane(xrCamera.transform.forward, Vector3.up);
            if (flatForward.sqrMagnitude < 0.0001f)
            {
                return;
            }

            float headYawDeg = Mathf.Atan2(flatForward.x, flatForward.z) * Mathf.Rad2Deg;

            if (horizonLockEnabled)
            {
                float yawError = Mathf.DeltaAngle(_lockedYawDeg, headYawDeg);
                if (Mathf.Abs(yawError) > yawDeadzoneDeg)
                {
                    float targetYaw = headYawDeg - Mathf.Sign(yawError) * yawDeadzoneDeg;
                    _lockedYawDeg = Mathf.SmoothDampAngle(_lockedYawDeg, targetYaw, ref _yawVelocity, yawSmoothTimeSeconds, Mathf.Infinity, dt);
                }

                // Strictly zero Roll and clamped mild Pitch so VR horizon stays rock-steady
                float headPitch = NormalizeSignedAngle(xrCamera.transform.eulerAngles.x);
                float clampedPitch = Mathf.Clamp(headPitch * 0.15f, -maxFollowPitchDeg, maxFollowPitchDeg);
                _hudArcPivot.rotation = Quaternion.Euler(clampedPitch, _lockedYawDeg, 0f);
            }
            else
            {
                _lockedYawDeg = Mathf.SmoothDampAngle(_lockedYawDeg, headYawDeg, ref _yawVelocity, yawSmoothTimeSeconds, Mathf.Infinity, dt);
                _hudArcPivot.rotation = Quaternion.Euler(0f, _lockedYawDeg, 0f);
            }
        }

        private void UpdateRaycastFocusAndSelect()
        {
            Ray activeRay;
            bool hasRay = TryGetActiveInteractionRay(out activeRay);
            FarsideHudPanelSlot hitSlot = FarsideHudPanelSlot.None;

            if (hasRay && Physics.Raycast(activeRay, out RaycastHit hit, maxRaycastDistance))
            {
                for (int i = 0; i < 3; i++)
                {
                    if (_panelColliders[i] != null && hit.collider == _panelColliders[i])
                    {
                        hitSlot = (FarsideHudPanelSlot)i;
                        break;
                    }
                }
            }

            if (hitSlot != _focusedPanel)
            {
                _focusedPanel = hitSlot;
                if (_focusedPanel != FarsideHudPanelSlot.None)
                {
                    SendGentleHoverHaptic();
                }
                onPanelFocusChanged?.Invoke(_focusedPanel);
            }

            // Always sample select rising edge unconditionally so holding trigger before hovering never misfires
            bool selectPressed = CheckSelectPressedThisFrame();

            if (_focusedPanel != FarsideHudPanelSlot.None && selectPressed)
            {
                DispatchPanelPrimarySelect(_focusedPanel);
            }
        }

        private bool TryGetActiveInteractionRay(out Ray ray)
        {
            // 1. Prefer right OpenXR controller pointer ray
            if (rightControllerRayOrigin != null && rightControllerRayOrigin.gameObject.activeInHierarchy)
            {
                ray = new Ray(rightControllerRayOrigin.position, rightControllerRayOrigin.forward);
                return true;
            }

            XRInputDevice rightHand = InputDevices.GetDeviceAtXRNode(XRNode.RightHand);
            if (rightHand.isValid &&
                rightHand.TryGetFeatureValue(XRCommonUsages.devicePosition, out Vector3 rPos) &&
                rightHand.TryGetFeatureValue(XRCommonUsages.deviceRotation, out Quaternion rRot))
            {
                Transform parent = xrCamera != null ? xrCamera.transform.parent : null;
                Vector3 worldPos = parent != null ? parent.TransformPoint(rPos) : rPos;
                Vector3 worldDir = parent != null ? parent.TransformDirection(rRot * Vector3.forward) : (rRot * Vector3.forward);
                ray = new Ray(worldPos, worldDir);
                return true;
            }

            // 2. Left OpenXR controller ray if assigned
            if (leftControllerRayOrigin != null && leftControllerRayOrigin.gameObject.activeInHierarchy)
            {
                ray = new Ray(leftControllerRayOrigin.position, leftControllerRayOrigin.forward);
                return true;
            }

            // 3. Desktop mouse pointer raycast when not in XR headset
            if (!XRSettings.isDeviceActive && xrCamera != null)
            {
#if ENABLE_INPUT_SYSTEM
                if (Mouse.current != null)
                {
                    ray = xrCamera.ScreenPointToRay(Mouse.current.position.ReadValue());
                    return true;
                }
#elif ENABLE_LEGACY_INPUT_MANAGER
                ray = xrCamera.ScreenPointToRay(Input.mousePosition);
                return true;
#endif
            }

            // 4. HMD gaze fallback ray
            if (xrCamera != null)
            {
                ray = new Ray(xrCamera.transform.position, xrCamera.transform.forward);
                return true;
            }

            ray = default;
            return false;
        }

        private bool CheckSelectPressedThisFrame()
        {
            XRInputDevice rightHand = InputDevices.GetDeviceAtXRNode(XRNode.RightHand);
            if (rightHand.isValid && rightHand.TryGetFeatureValue(XRCommonUsages.triggerButton, out bool triggerDown))
            {
                bool risingEdge = triggerDown && !_lastRightTriggerPressed;
                _lastRightTriggerPressed = triggerDown;
                if (risingEdge)
                {
                    return true;
                }
            }
            else
            {
                _lastRightTriggerPressed = false;
            }

            if (!XRSettings.isDeviceActive)
            {
#if ENABLE_INPUT_SYSTEM
                if (Mouse.current != null && Mouse.current.leftButton.wasPressedThisFrame)
                {
                    return true;
                }
#elif ENABLE_LEGACY_INPUT_MANAGER
                if (Input.GetMouseButtonDown(0))
                {
                    return true;
                }
#endif
            }

            return false;
        }

        private void DispatchPanelPrimarySelect(FarsideHudPanelSlot slot)
        {
            switch (slot)
            {
                case FarsideHudPanelSlot.OrbitalTelemetry:
                    if (orbitManager != null)
                    {
                        orbitManager.ToggleSpaceMode();
                    }
                    break;

                case FarsideHudPanelSlot.RelayStatus:
                    if (orbitManager != null)
                    {
                        for (int i = 0; i < 3; i++)
                        {
                            if (orbitManager.GetRelayStatus(i).state != FarsideRelayAlignmentState.Online)
                            {
                                orbitManager.StepRelayNodeClick(i);
                                break;
                            }
                        }
                    }
                    break;

                case FarsideHudPanelSlot.SpaceMailbox:
                    if (mailboxPanel != null)
                    {
                        mailboxPanel.TriggerPrimaryAction();
                    }
                    break;
            }
        }

        private void ArrangePanelsOnStereoArc(float dt)
        {
            bool isShared = orbitManager != null && orbitManager.CurrentSpaceMode == FarsideSpaceMode.SharedSpace;
            float radius = isShared ? sharedSpaceArcRadiusMeters : fullSpaceArcRadiusMeters;
            float wingAngle = isShared ? sharedSpaceWingYawDeg : fullSpaceWingYawDeg;
            float modeScale = isShared ? panelScaleSharedSpace : panelScaleFullSpace;

            float[] slotYaw = { -wingAngle, 0f, wingAngle };
            float[] slotYOffset = { wingPanelVerticalOffset, centerPanelVerticalOffset, wingPanelVerticalOffset };

            bool isAlert = orbitManager != null && orbitManager.Telemetry.inFarsideBlackout;
            bool isMailboxTx = mailboxPanel != null &&
                               (mailboxPanel.CurrentState == FarsideMailboxState.UplinkTransmitting ||
                                mailboxPanel.CurrentState == FarsideMailboxState.AwaitingEarthReply);

            for (int i = 0; i < 3; i++)
            {
                Transform panel = _panelRoots[i];
                if (panel == null)
                {
                    continue;
                }

                bool isFocused = _focusedPanel == (FarsideHudPanelSlot)i;
                _panelFocusWeight[i] = Mathf.Lerp(_panelFocusWeight[i], isFocused ? 1f : 0f, Mathf.Clamp01(focusTransitionSpeed * dt));

                bool foldWing = _focusModeFolded && i != 1;
                float effectiveRadius = radius - _panelFocusWeight[i] * focusForwardLiftMeters;
                float yawDeg = foldWing ? slotYaw[i] * 1.28f : slotYaw[i];
                float yawRad = yawDeg * Mathf.Deg2Rad;

                Vector3 targetLocalPos = new Vector3(
                    Mathf.Sin(yawRad) * effectiveRadius,
                    slotYOffset[i],
                    Mathf.Cos(yawRad) * effectiveRadius);

                Quaternion targetLocalRot = Quaternion.Euler(i == 1 ? 6f : 3f, yawDeg, 0f);

                panel.localPosition = Vector3.Lerp(panel.localPosition, targetLocalPos, Mathf.Clamp01(focusTransitionSpeed * dt));
                panel.localRotation = Quaternion.Slerp(panel.localRotation, targetLocalRot, Mathf.Clamp01(focusTransitionSpeed * dt));

                float baseScale = (panel.GetComponent<Canvas>() != null ? 0.001f : 1f) * modeScale;
                float foldMultiplier = foldWing ? 0.25f : 1f;
                float targetScale = baseScale * foldMultiplier * Mathf.Lerp(1f, focusScaleMultiplier, _panelFocusWeight[i]);
                panel.localScale = Vector3.Lerp(panel.localScale, Vector3.one * targetScale, Mathf.Clamp01(focusTransitionSpeed * dt));

                if (_panelBorderImages[i] != null)
                {
                    Color baseBorder = (i == 0 && isAlert) || (i == 2 && isMailboxTx)
                        ? alertBorderColor
                        : idleBorderColor;
                    _panelBorderImages[i].color = Color.Lerp(baseBorder, focusedBorderColor, _panelFocusWeight[i]);
                }
            }
        }

        private void RefreshPanelTelemetryText()
        {
            // Panel 0: Orbital Telemetry
            if (_panelBodyTexts[0] != null)
            {
                _sb.Clear();
                if (orbitManager != null)
                {
                    FarsideOrbitalTelemetry t = orbitManager.Telemetry;
                    _sb.AppendLine($"MISSION : {t.missionCode} ({t.landerCallsign})");
                    _sb.AppendLine($"SITE    : {t.outpostName}");
                    _sb.AppendLine($"SPACE   : {(t.spaceMode == FarsideSpaceMode.SharedSpace ? "SHARED SPACE (PASSTHROUGH)" : "FULL SPACE (IMMERSIVE VR)")}");
                    _sb.AppendLine($"ORBIT   : {t.orbitAltitudeKm:0.0} KM  |  PHASE {t.orbitalPhaseDeg:000}°");
                    _sb.AppendLine($"YAW DRFT: {t.yawDriftDegPerSec:0.00} °/s  |  PROP {t.propellantPct:0.0}%");
                    _sb.AppendLine($"COMMS   : {(t.inFarsideBlackout ? "LOSS OF SIGNAL (FARSIDE BLACKOUT)" : "L2 CORRIDOR ACTIVE")} ({t.commsSnrDb:+0.0;-0.0} dB)");
                    _sb.AppendLine($"COMFORT : HORIZON LOCK {(horizonLockEnabled ? "ON" : "OFF")} · ROLL 0°");
                    _sb.AppendLine("[Click / M] Switch Space Mode | [Shift] SAS Damp");
                }
                else
                {
                    _sb.AppendLine("Awaiting FarsideSpatialOrbitManager...");
                }
                _panelBodyTexts[0].text = _sb.ToString();
            }

            // Panel 1: Relay Status
            if (_panelBodyTexts[1] != null)
            {
                _sb.Clear();
                if (orbitManager != null)
                {
                    _sb.AppendLine($"L2 RELAY MESH SYNC : {orbitManager.OnlineRelayCount} / 3");
                    _sb.AppendLine("----------------------------------------");
                    for (int i = 0; i < 3; i++)
                    {
                        FarsideRelayNodeStatus r = orbitManager.GetRelayStatus(i);
                        int pct = Mathf.RoundToInt(r.alignmentProgress * 100f);
                        _sb.AppendLine($"[{i + 1}] {r.displayNameEn}");
                        _sb.AppendLine($"    {r.state.ToString().ToUpperInvariant()} ({pct:000}%) · {r.sectorSummary}");
                    }
                    _sb.AppendLine();
                    _sb.AppendLine(orbitManager.AllRelaysOnline
                        ? "STATUS: 3-NODE MESH LOCKED -> SPACE MAILBOX UNLOCKED"
                        : "ACTION: Click Window C or Hold [1/2/3] to align relays");
                }
                else
                {
                    _sb.AppendLine("Awaiting Relay Telemetry...");
                }
                _panelBodyTexts[1].text = _sb.ToString();
            }

            // Panel 2: Space Mailbox
            if (_panelBodyTexts[2] != null && mailboxPanel != null)
            {
                _panelBodyTexts[2].text = mailboxPanel.FormattedPanelText;
            }
        }

        private static void SendGentleHoverHaptic()
        {
            XRInputDevice rightHand = InputDevices.GetDeviceAtXRNode(XRNode.RightHand);
            if (rightHand.isValid && rightHand.TryGetHapticCapabilities(out HapticCapabilities caps) && caps.supportsImpulse)
            {
                rightHand.SendHapticImpulse(0u, 0.14f, 0.02f);
            }
        }

        private static float NormalizeSignedAngle(float angleDeg)
        {
            angleDeg %= 360f;
            if (angleDeg > 180f) angleDeg -= 360f;
            if (angleDeg < -180f) angleDeg += 360f;
            return angleDeg;
        }

        private static Font GetSafeBuiltinFont()
        {
            Font font = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf");
            if (font != null)
            {
                return font;
            }

            try
            {
                font = Resources.GetBuiltinResource<Font>("Arial.ttf");
            }
            catch (Exception)
            {
                font = null;
            }

            return font != null ? font : Font.CreateDynamicFontFromOSFont("Arial", 20);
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
