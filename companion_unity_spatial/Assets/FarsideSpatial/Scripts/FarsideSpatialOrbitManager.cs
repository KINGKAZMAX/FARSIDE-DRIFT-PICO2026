// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.
// Unity 2022.3 LTS / Unity 6 + PICO Unity OpenXR / PICO Spatial SDK Companion Module
// FARSIDE MISSION CONTROL — Spatial Shared-Space Companion

using System;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Events;
using UnityEngine.XR;
#if ENABLE_INPUT_SYSTEM
using UnityEngine.InputSystem;
#endif
using XRInputDevice = UnityEngine.XR.InputDevice;
using XRCommonUsages = UnityEngine.XR.CommonUsages;

namespace FarsideSpatial
{
    /// <summary>
    /// Operating presentation mode for PICO OS 6 Spatial / Unity OpenXR apps.
    /// SharedSpace renders over passthrough inside a compact tabletop volume;
    /// FullSpace owns the full 360-degree lunar farside orbital environment.
    /// </summary>
    public enum FarsideSpaceMode
    {
        SharedSpace = 0,
        FullSpace = 1
    }

    /// <summary>
    /// Mirrors EFarsideRelayState from UE 5.5 FarsideDriftCore (FarsideDriftTypes.h).
    /// </summary>
    public enum FarsideRelayAlignmentState
    {
        Offline = 0,
        Aligning = 1,
        Online = 2
    }

    [Serializable]
    public struct FarsideRelayNodeStatus
    {
        public string relayId;
        public string displayNameEn;
        public string displayNameZh;
        public string sectorSummary;
        public Vector2 lunarLatLonDeg;
        public FarsideRelayAlignmentState state;
        [Range(0f, 1f)] public float alignmentProgress;
        public float harmonicFrequencyHz;
    }

    [Serializable]
    public struct FarsideOrbitalTelemetry
    {
        public string missionCode;
        public string landerCallsign;
        public string outpostName;
        public float orbitAltitudeKm;
        public float orbitalPhaseDeg;
        public float yawDriftDegPerSec;
        public float propellantPct;
        public float commsSnrDb;
        public bool inFarsideBlackout;
        public int onlineRelayCount;
        public int requiredRelayCount;
        public FarsideSpaceMode spaceMode;
    }

    [Serializable]
    public class SpaceModeChangedEvent : UnityEvent<FarsideSpaceMode> { }

    [Serializable]
    public class RelayStateChangedEvent : UnityEvent<int, FarsideRelayNodeStatus> { }

    /// <summary>
    /// Manages Shared Space <-> Full Space awareness, an interactive 3D holographic lunar orbit globe
    /// (supporting OpenXR InputDevice / XRI grab-rotate & two-hand pinch scale plus desktop mouse fallback),
    /// 3 lunar farside relay nodes (Alpha / Beta / Gamma), and smooth inertial orbital drift physics.
    /// </summary>
    [DisallowMultipleComponent]
    public class FarsideSpatialOrbitManager : MonoBehaviour
    {
        private const float MaxSafeDeltaTime = 0.033f; // Mirrors UE FarsideDriftCore MaxPhysicsDeltaTime

        [Header("Space Mode (PICO OS 6 Shared Space <-> Full Space)")]
        [SerializeField] private FarsideSpaceMode currentSpaceMode = FarsideSpaceMode.SharedSpace;
        [SerializeField] private bool autoDetectOpenXRBlendMode = true;
        [SerializeField] private Camera xrCamera;
        [SerializeField] private GameObject fullSpaceStarfieldRoot;
        [SerializeField] private Color fullSpaceBackdropColor = new Color(0.008f, 0.016f, 0.035f, 1f);
        [SerializeField] private Vector3 sharedSpaceGlobeOffset = new Vector3(0f, -0.18f, 1.05f);
        [SerializeField] private Vector3 fullSpaceGlobeOffset = new Vector3(0f, -0.10f, 1.35f);
        [SerializeField] private float sharedSpaceDefaultScale = 0.42f;
        [SerializeField] private float fullSpaceDefaultScale = 0.82f;
        [SerializeField] private float modeTransitionSpeed = 6f;

        [Header("Interactive 3D Lunar Orbit Globe")]
        [SerializeField] private Transform lunarGlobeRoot;
        [SerializeField] private Renderer lunarGlobeRenderer;
        [SerializeField] private Shader lunarHologramShader;
        [SerializeField] private bool autoBuildFallbackGlobe = true;
        [SerializeField] private float minGlobeScale = 0.25f;
        [SerializeField] private float maxGlobeScale = 1.35f;
        [SerializeField] private float grabRotateSensitivity = 160f;
        [SerializeField] private float desktopDragSensitivity = 0.35f;
        [SerializeField] private float desktopZoomSensitivity = 0.12f;

        [Header("Orbital Drift Physics (SELENE-09 / DUSK-4)")]
        [SerializeField] private float baseOrbitAltitudeKm = 112.4f;
        [SerializeField] private float orbitalAngularSpeedDegPerSec = 4.8f;
        [SerializeField] private float residualYawDriftDegPerSec = 3.2f;
        [SerializeField] private float driftDampingPerSecond = 0.45f;
        [SerializeField] private float propellantRemainingPct = 64.0f;
        [SerializeField] private float relayAlignRatePerSecond = 0.42f;

        [Header("Events")]
        public SpaceModeChangedEvent onSpaceModeChanged = new SpaceModeChangedEvent();
        public RelayStateChangedEvent onRelayStateChanged = new RelayStateChangedEvent();
        public UnityEvent onAllRelaysOnline = new UnityEvent();

        private readonly List<XRDisplaySubsystem> _displaySubsystems = new List<XRDisplaySubsystem>();
        private readonly FarsideRelayNodeStatus[] _relays = new FarsideRelayNodeStatus[3];
        private readonly Transform[] _relayMarkerTransforms = new Transform[3];
        private readonly Renderer[] _relayMarkerRenderers = new Renderer[3];

        private Transform _orbitRingRoot;
        private Transform _landerMarker;
        private Transform _l2RelayMarker;
        private Material _globeMaterialInstance;
        private readonly Material[] _relayMaterialInstances = new Material[3];
        private readonly List<Material> _ownedRuntimeMaterials = new List<Material>();

        private FarsideOrbitalTelemetry _telemetry;
        private Vector3 _angularVelocityDeg;
        private float _targetScale;
        private float _currentScale;
        private float _orbitalPhaseDeg = 148f; // Starts approaching lunar farside shadow entry
        private float _currentYawDriftDegPerSec;
        private float _modeRepositionTimer;
        private bool _isPausedBySystem;
        private bool _allRelaysNotified;

        // OpenXR / XRI grab & two-hand pinch scale state
        private bool _leftGrabbing;
        private bool _rightGrabbing;
        private bool _wasTwoHandPinching;
        private Vector3 _lastSingleHandPos;
        private float _lastTwoHandDistance;
        private float _scaleAtPinchStart;
        private bool _externalXriGrabActive;

        // Desktop mouse fallback drag state
        private bool _desktopDragging;
        private Vector2 _lastMousePosition;

        private static readonly int PropBlackoutAmount = Shader.PropertyToID("_BlackoutAmount");
        private static readonly int PropRelayLockRatio = Shader.PropertyToID("_RelayLockRatio");
        private static readonly int PropSunDirection = Shader.PropertyToID("_SunDirection");
        private static readonly int PropGlobalOpacity = Shader.PropertyToID("_GlobalOpacity");

        public FarsideSpaceMode CurrentSpaceMode => currentSpaceMode;
        public FarsideOrbitalTelemetry Telemetry => _telemetry;
        public int OnlineRelayCount => CountOnlineRelays();
        public bool AllRelaysOnline => CountOnlineRelays() >= _relays.Length;
        public Transform LunarGlobeRoot => lunarGlobeRoot;

        private void Awake()
        {
            if (xrCamera == null)
            {
                xrCamera = Camera.main;
            }

            InitializeRelayDefinitions();
            EnsureLunarGlobeHierarchy();

            _currentYawDriftDegPerSec = residualYawDriftDegPerSec;
            _targetScale = currentSpaceMode == FarsideSpaceMode.SharedSpace ? sharedSpaceDefaultScale : fullSpaceDefaultScale;
            _currentScale = _targetScale;

            ApplySpaceModeVisuals(currentSpaceMode, immediate: true);
            RefreshTelemetrySnapshot();
        }

        private void OnDestroy()
        {
            for (int i = 0; i < _ownedRuntimeMaterials.Count; i++)
            {
                if (_ownedRuntimeMaterials[i] != null)
                {
                    Destroy(_ownedRuntimeMaterials[i]);
                }
            }
            _ownedRuntimeMaterials.Clear();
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

            PollOpenXRSpaceBlendMode();
            HandleOpenXRControllerManipulation(dt);
            HandleDesktopFallbackInput(dt);
            StepOrbitalDriftPhysics(dt);
            UpdateGlobeTransformAndShader(dt);
            RefreshTelemetrySnapshot();
        }

        /// <summary>
        /// Switches between PICO OS 6 Shared Space (transparent passthrough tabletop volume)
        /// and Full Space (immersive 360-degree lunar farside orbit).
        /// </summary>
        public void SetSpaceMode(FarsideSpaceMode mode, bool immediate = false)
        {
            if (currentSpaceMode == mode && !immediate)
            {
                return;
            }

            currentSpaceMode = mode;
            _targetScale = mode == FarsideSpaceMode.SharedSpace ? sharedSpaceDefaultScale : fullSpaceDefaultScale;
            _modeRepositionTimer = immediate ? 0f : 1.15f;
            ApplySpaceModeVisuals(mode, immediate);
            RefreshTelemetrySnapshot();
            onSpaceModeChanged?.Invoke(currentSpaceMode);
        }

        public void ToggleSpaceMode()
        {
            SetSpaceMode(currentSpaceMode == FarsideSpaceMode.SharedSpace
                ? FarsideSpaceMode.FullSpace
                : FarsideSpaceMode.SharedSpace);
        }

        /// <summary>
        /// Bridge hook for PICO Spatial SDK / Android Activity lifecycle callbacks.
        /// </summary>
        public void NotifyExternalSpaceModeChanged(bool isFullSpace)
        {
            autoDetectOpenXRBlendMode = false;
            SetSpaceMode(isFullSpace ? FarsideSpaceMode.FullSpace : FarsideSpaceMode.SharedSpace);
        }

        /// <summary>
        /// XR Interaction Toolkit (XRGrabInteractable) SelectEntered hook.
        /// Bind this in Inspector if attaching an XRI XRGrabInteractable to LunarGlobeRoot.
        /// </summary>
        public void OnXRGrabStart()
        {
            _externalXriGrabActive = true;
            _angularVelocityDeg = Vector3.zero;
        }

        /// <summary>
        /// XR Interaction Toolkit (XRGrabInteractable) SelectExited hook.
        /// </summary>
        public void OnXRGrabEnd()
        {
            _externalXriGrabActive = false;
        }

        /// <summary>
        /// External two-hand pinch / UI slider scale setter (meters).
        /// </summary>
        public void SetGlobeScale(float scaleMeters)
        {
            _targetScale = Mathf.Clamp(scaleMeters, minGlobeScale, maxGlobeScale);
        }

        /// <summary>
        /// Returns a read-only copy of relay node status (0=Alpha, 1=Beta, 2=Gamma).
        /// </summary>
        public FarsideRelayNodeStatus GetRelayStatus(int index)
        {
            if (index < 0 || index >= _relays.Length)
            {
                return default;
            }

            return _relays[index];
        }

        /// <summary>
        /// Advances alignment of a specific relay node (0=Alpha, 1=Beta, 2=Gamma).
        /// Returns true when the node reaches Online lock.
        /// </summary>
        public bool AdvanceRelayAlignment(int index, float deltaProgress)
        {
            if (index < 0 || index >= _relays.Length)
            {
                return false;
            }

            FarsideRelayNodeStatus node = _relays[index];
            if (node.state == FarsideRelayAlignmentState.Online)
            {
                return true;
            }

            node.alignmentProgress = Mathf.Clamp01(node.alignmentProgress + Mathf.Max(0f, deltaProgress));
            node.state = node.alignmentProgress >= 0.999f
                ? FarsideRelayAlignmentState.Online
                : (node.alignmentProgress > 0f ? FarsideRelayAlignmentState.Aligning : FarsideRelayAlignmentState.Offline);

            if (node.state == FarsideRelayAlignmentState.Online)
            {
                node.alignmentProgress = 1f;
                SendControllerHaptics(XRNode.RightHand, 0.55f, 0.12f);
            }
            else
            {
                SendControllerHaptics(XRNode.RightHand, 0.18f, 0.03f);
            }

            _relays[index] = node;
            UpdateRelayMarkerVisual(index);
            onRelayStateChanged?.Invoke(index, node);

            if (AllRelaysOnline && !_allRelaysNotified)
            {
                _allRelaysNotified = true;
                SendControllerHaptics(XRNode.LeftHand, 0.65f, 0.18f);
                SendControllerHaptics(XRNode.RightHand, 0.65f, 0.18f);
                onAllRelaysOnline?.Invoke();
            }

            RefreshTelemetrySnapshot();
            return node.state == FarsideRelayAlignmentState.Online;
        }

        /// <summary>
        /// Cycles or completes a relay node in a single interaction click (ideal for Spatial HUD & demo).
        /// Offline -> Aligning (50%) -> Online (100%).
        /// </summary>
        public void StepRelayNodeClick(int index)
        {
            if (index < 0 || index >= _relays.Length)
            {
                return;
            }

            if (_relays[index].state == FarsideRelayAlignmentState.Offline)
            {
                AdvanceRelayAlignment(index, 0.52f);
            }
            else if (_relays[index].state == FarsideRelayAlignmentState.Aligning)
            {
                AdvanceRelayAlignment(index, 0.52f);
            }
        }

        /// <summary>
        /// Damps residual RCS yaw drift (analogous to SAS stabilization in Act 02).
        /// </summary>
        public void ApplyRcsStabilizationPulse()
        {
            _currentYawDriftDegPerSec *= 0.25f;
            if (Mathf.Abs(_currentYawDriftDegPerSec) < 0.08f)
            {
                _currentYawDriftDegPerSec = 0f;
            }

            _angularVelocityDeg *= 0.2f;
            SendControllerHaptics(XRNode.LeftHand, 0.28f, 0.05f);
        }

        /// <summary>
        /// Resets relays and orbital drift back to Act 02 farside blackout initial conditions.
        /// </summary>
        public void ResetOrbitalMissionState()
        {
            _allRelaysNotified = false;
            _orbitalPhaseDeg = 148f;
            _currentYawDriftDegPerSec = residualYawDriftDegPerSec;
            _angularVelocityDeg = Vector3.zero;
            propellantRemainingPct = 64.0f;

            for (int i = 0; i < _relays.Length; i++)
            {
                _relays[i].state = FarsideRelayAlignmentState.Offline;
                _relays[i].alignmentProgress = 0f;
                UpdateRelayMarkerVisual(i);
                onRelayStateChanged?.Invoke(i, _relays[i]);
            }

            RefreshTelemetrySnapshot();
        }

        private void InitializeRelayDefinitions()
        {
            _relays[0] = new FarsideRelayNodeStatus
            {
                relayId = "RELAY_ALPHA",
                displayNameEn = "Node Alpha · Power Bus Phase",
                displayNameZh = "节点 Alpha · 发电稳压锁相",
                sectorSummary = "Generator Sector (45.2°S, 174.1°E)",
                lunarLatLonDeg = new Vector2(-45.2f, 174.1f),
                state = FarsideRelayAlignmentState.Offline,
                alignmentProgress = 0f,
                harmonicFrequencyHz = 240f
            };

            _relays[1] = new FarsideRelayNodeStatus
            {
                relayId = "RELAY_BETA",
                displayNameEn = "Node Beta · L2 Harmonic Dish",
                displayNameZh = "节点 Beta · L2 谐波校准",
                sectorSummary = "Mining Ridge (46.8°S, 178.4°E)",
                lunarLatLonDeg = new Vector2(-46.8f, 178.4f),
                state = FarsideRelayAlignmentState.Offline,
                alignmentProgress = 0f,
                harmonicFrequencyHz = 360f
            };

            _relays[2] = new FarsideRelayNodeStatus
            {
                relayId = "RELAY_GAMMA",
                displayNameEn = "Node Gamma · Stabilizer Gyro",
                displayNameZh = "节点 Gamma · 陀螺核心替换",
                sectorSummary = "Rover Ridge (48.1°S, -176.2°W)",
                lunarLatLonDeg = new Vector2(-48.1f, -176.2f),
                state = FarsideRelayAlignmentState.Offline,
                alignmentProgress = 0f,
                harmonicFrequencyHz = 480f
            };
        }

        private void EnsureLunarGlobeHierarchy()
        {
            if (lunarGlobeRoot == null && autoBuildFallbackGlobe)
            {
                GameObject rootObj = new GameObject("FarsideLunarOrbitGlobe");
                rootObj.transform.SetParent(transform, false);
                lunarGlobeRoot = rootObj.transform;

                GameObject sphere = GameObject.CreatePrimitive(PrimitiveType.Sphere);
                sphere.name = "LunarHologramSphere";
                sphere.transform.SetParent(lunarGlobeRoot, false);
                sphere.transform.localScale = Vector3.one;
                lunarGlobeRenderer = sphere.GetComponent<Renderer>();
            }

            if (lunarGlobeRenderer != null)
            {
                Shader shader = lunarHologramShader != null
                    ? lunarHologramShader
                    : Shader.Find("FarsideSpatial/LunarHologram");

                if (shader != null)
                {
                    _globeMaterialInstance = new Material(shader) { name = "M_FarsideLunarHologram_Inst" };
                    _ownedRuntimeMaterials.Add(_globeMaterialInstance);
                    lunarGlobeRenderer.sharedMaterial = _globeMaterialInstance;
                }
                else
                {
                    _globeMaterialInstance = lunarGlobeRenderer.material;
                    if (_globeMaterialInstance != null)
                    {
                        _ownedRuntimeMaterials.Add(_globeMaterialInstance);
                    }
                }
            }

            if (lunarGlobeRoot == null)
            {
                return;
            }

            BuildOrbitRingAndMarkers();
        }

        private void BuildOrbitRingAndMarkers()
        {
            // Equatorial / inclined orbital track ring around the lunar globe
            GameObject ringObj = new GameObject("OrbitalTrackRing");
            ringObj.transform.SetParent(lunarGlobeRoot, false);
            ringObj.transform.localRotation = Quaternion.Euler(14f, 0f, -18f);
            _orbitRingRoot = ringObj.transform;

            LineRenderer lr = ringObj.AddComponent<LineRenderer>();
            lr.useWorldSpace = false;
            lr.loop = true;
            lr.widthMultiplier = 0.0045f;
            lr.positionCount = 72;
            Shader unlitShader = Shader.Find("Sprites/Default") ?? Shader.Find("Unlit/Color");
            if (unlitShader != null)
            {
                Material ringMat = new Material(unlitShader);
                _ownedRuntimeMaterials.Add(ringMat);
                lr.sharedMaterial = ringMat;
            }
            lr.startColor = new Color(0.22f, 0.78f, 1f, 0.65f);
            lr.endColor = new Color(0.96f, 0.62f, 0.04f, 0.65f);

            const float orbitRadius = 0.68f;
            for (int i = 0; i < 72; i++)
            {
                float rad = (i / 72f) * Mathf.PI * 2f;
                lr.SetPosition(i, new Vector3(Mathf.Cos(rad) * orbitRadius, 0f, Mathf.Sin(rad) * orbitRadius));
            }

            // DUSK-4 Lander orbital marker
            GameObject lander = GameObject.CreatePrimitive(PrimitiveType.Cube);
            lander.name = "Dusk4OrbitalMarker";
            lander.transform.SetParent(_orbitRingRoot, false);
            lander.transform.localScale = Vector3.one * 0.036f;
            DestroyColliderIfPresent(lander);
            ApplyUnlitTint(lander.GetComponent<Renderer>(), new Color(0.96f, 0.62f, 0.04f, 1f), _ownedRuntimeMaterials);
            _landerMarker = lander.transform;

            // Lagrange L2 Halo Relay marker beyond lunar farside
            GameObject l2 = GameObject.CreatePrimitive(PrimitiveType.Sphere);
            l2.name = "LagrangeL2RelayMarker";
            l2.transform.SetParent(lunarGlobeRoot, false);
            l2.transform.localPosition = new Vector3(0f, 0.14f, -0.92f);
            l2.transform.localScale = Vector3.one * 0.042f;
            DestroyColliderIfPresent(l2);
            ApplyUnlitTint(l2.GetComponent<Renderer>(), new Color(0.22f, 0.85f, 1f, 1f), _ownedRuntimeMaterials);
            _l2RelayMarker = l2.transform;

            // 3 Lunar Farside Relay Nodes on Aitken-Ridge coordinates
            for (int i = 0; i < _relays.Length; i++)
            {
                GameObject marker = GameObject.CreatePrimitive(PrimitiveType.Sphere);
                marker.name = _relays[i].relayId;
                marker.transform.SetParent(lunarGlobeRoot, false);
                marker.transform.localScale = Vector3.one * 0.048f;
                marker.transform.localPosition = LatLonToUnitSphere(_relays[i].lunarLatLonDeg) * 0.515f;

                Renderer rend = marker.GetComponent<Renderer>();
                _relayMarkerTransforms[i] = marker.transform;
                _relayMarkerRenderers[i] = rend;
                if (rend != null && unlitShader != null)
                {
                    _relayMaterialInstances[i] = new Material(unlitShader);
                    _ownedRuntimeMaterials.Add(_relayMaterialInstances[i]);
                    rend.sharedMaterial = _relayMaterialInstances[i];
                }

                UpdateRelayMarkerVisual(i);
            }
        }

        private void PollOpenXRSpaceBlendMode()
        {
            if (!autoDetectOpenXRBlendMode || !XRSettings.isDeviceActive)
            {
                return;
            }

            _displaySubsystems.Clear();
            SubsystemManager.GetSubsystems(_displaySubsystems);
            for (int i = 0; i < _displaySubsystems.Count; i++)
            {
                XRDisplaySubsystem display = _displaySubsystems[i];
                if (display != null && display.running)
                {
                    // Transparent passthrough blend mode indicates Shared Space / MR; opaque indicates Full Space VR.
                    FarsideSpaceMode detected = display.displayOpaque
                        ? FarsideSpaceMode.FullSpace
                        : FarsideSpaceMode.SharedSpace;
                    if (detected != currentSpaceMode)
                    {
                        SetSpaceMode(detected);
                    }
                    break;
                }
            }
        }

        private void HandleOpenXRControllerManipulation(float dt)
        {
            if (_externalXriGrabActive || lunarGlobeRoot == null)
            {
                return;
            }

            XRInputDevice leftHand = InputDevices.GetDeviceAtXRNode(XRNode.LeftHand);
            XRInputDevice rightHand = InputDevices.GetDeviceAtXRNode(XRNode.RightHand);

            bool leftValid = leftHand.isValid;
            bool rightValid = rightHand.isValid;
            if (!leftValid && !rightValid)
            {
                return;
            }

            bool leftGrip = ReadGrabOrPinch(leftHand);
            bool rightGrip = ReadGrabOrPinch(rightHand);

            bool hasLeftPos = leftValid && leftHand.TryGetFeatureValue(XRCommonUsages.devicePosition, out Vector3 leftPos);
            bool hasRightPos = rightValid && rightHand.TryGetFeatureValue(XRCommonUsages.devicePosition, out Vector3 rightPos);

            // Two-hand pinch / grip zoom
            if (leftGrip && rightGrip && hasLeftPos && hasRightPos)
            {
                float handDist = Vector3.Distance(leftPos, rightPos);
                if (!(_leftGrabbing && _rightGrabbing))
                {
                    _lastTwoHandDistance = Mathf.Max(0.05f, handDist);
                    _scaleAtPinchStart = _targetScale;
                }
                else
                {
                    float ratio = handDist / Mathf.Max(0.05f, _lastTwoHandDistance);
                    _targetScale = Mathf.Clamp(_scaleAtPinchStart * ratio, minGlobeScale, maxGlobeScale);
                }

                _leftGrabbing = true;
                _rightGrabbing = true;
                _wasTwoHandPinching = true;
                return;
            }

            // One-hand grab rotation
            bool singleRight = rightGrip && hasRightPos;
            bool singleLeft = !singleRight && leftGrip && hasLeftPos;

            if (singleRight || singleLeft)
            {
                Vector3 handPos = singleRight ? rightPos : leftPos;
                bool wasGrabbingSame = singleRight ? _rightGrabbing : _leftGrabbing;

                if (wasGrabbingSame && !_wasTwoHandPinching)
                {
                    Vector3 delta = handPos - _lastSingleHandPos;
                    float yawDelta = -delta.x * grabRotateSensitivity;
                    float pitchDelta = delta.y * grabRotateSensitivity;
                    lunarGlobeRoot.Rotate(Vector3.up, yawDelta, Space.World);
                    lunarGlobeRoot.Rotate(Vector3.right, pitchDelta, Space.World);
                    _angularVelocityDeg = new Vector3(pitchDelta / dt, yawDelta / dt, 0f) * 0.25f;
                }

                _lastSingleHandPos = handPos;
            }

            // Right primary button (A) advances next unaligned relay (Focus Mode on left Y is owned by FarsideMultiWindowHUD)
            if (rightValid && rightHand.TryGetFeatureValue(XRCommonUsages.primaryButton, out bool rightPrimary) && rightPrimary)
            {
                AlignFirstIncompleteRelay(relayAlignRatePerSecond * dt);
            }

            _leftGrabbing = leftGrip;
            _rightGrabbing = rightGrip;
            _wasTwoHandPinching = false;
        }

        private void HandleDesktopFallbackInput(float dt)
        {
            bool toggleSpacePressed = false;
            bool stabilizePressed = false;
            bool resetPressed = false;
            bool align1Held = false;
            bool align2Held = false;
            bool align3Held = false;
            bool leftMouseDown = false;
            bool leftMouseHeld = false;
            Vector2 mousePos = Vector2.zero;
            float scrollDelta = 0f;

#if ENABLE_INPUT_SYSTEM
            Keyboard kb = Keyboard.current;
            if (kb != null)
            {
                toggleSpacePressed = kb.mKey.wasPressedThisFrame;
                stabilizePressed = kb.leftShiftKey.wasPressedThisFrame;
                resetPressed = kb.rKey.wasPressedThisFrame;
                align1Held = kb.digit1Key.isPressed;
                align2Held = kb.digit2Key.isPressed;
                align3Held = kb.digit3Key.isPressed;
            }

            Mouse mouse = Mouse.current;
            if (mouse != null)
            {
                leftMouseDown = mouse.leftButton.wasPressedThisFrame;
                leftMouseHeld = mouse.leftButton.isPressed;
                mousePos = mouse.position.ReadValue();
                scrollDelta = mouse.scroll.ReadValue().y * 0.01f;
            }
#elif ENABLE_LEGACY_INPUT_MANAGER
            toggleSpacePressed = Input.GetKeyDown(KeyCode.M);
            stabilizePressed = Input.GetKeyDown(KeyCode.LeftShift);
            resetPressed = Input.GetKeyDown(KeyCode.R);
            align1Held = Input.GetKey(KeyCode.Alpha1);
            align2Held = Input.GetKey(KeyCode.Alpha2);
            align3Held = Input.GetKey(KeyCode.Alpha3);
            leftMouseDown = Input.GetMouseButtonDown(0);
            leftMouseHeld = Input.GetMouseButton(0);
            mousePos = Input.mousePosition;
            scrollDelta = Input.mouseScrollDelta.y;
#endif

            if (toggleSpacePressed)
            {
                ToggleSpaceMode();
            }

            if (stabilizePressed)
            {
                ApplyRcsStabilizationPulse();
            }

            if (resetPressed)
            {
                ResetOrbitalMissionState();
            }

            if (align1Held) AdvanceRelayAlignment(0, relayAlignRatePerSecond * dt);
            if (align2Held) AdvanceRelayAlignment(1, relayAlignRatePerSecond * dt);
            if (align3Held) AdvanceRelayAlignment(2, relayAlignRatePerSecond * dt);

            if (lunarGlobeRoot == null)
            {
                return;
            }

            if (Mathf.Abs(scrollDelta) > 0.001f)
            {
                _targetScale = Mathf.Clamp(_targetScale + scrollDelta * desktopZoomSensitivity, minGlobeScale, maxGlobeScale);
            }

            if (leftMouseDown)
            {
                // Click directly on a relay marker sphere on the globe to step alignment, otherwise drag-rotate globe
                if (!TryDesktopClickRelayMarker(mousePos))
                {
                    _desktopDragging = true;
                    _lastMousePosition = mousePos;
                }
            }
            else if (leftMouseHeld && _desktopDragging)
            {
                Vector2 delta = mousePos - _lastMousePosition;
                _lastMousePosition = mousePos;
                float yawDelta = -delta.x * desktopDragSensitivity;
                float pitchDelta = delta.y * desktopDragSensitivity;
                lunarGlobeRoot.Rotate(Vector3.up, yawDelta, Space.World);
                lunarGlobeRoot.Rotate(Vector3.right, pitchDelta, Space.World);
                _angularVelocityDeg = new Vector3(pitchDelta / dt, yawDelta / dt, 0f) * 0.15f;
            }
            else if (!leftMouseHeld)
            {
                _desktopDragging = false;
            }
        }

        private bool TryDesktopClickRelayMarker(Vector2 screenPos)
        {
            if (xrCamera == null)
            {
                return false;
            }

            Ray ray = xrCamera.ScreenPointToRay(screenPos);
            if (Physics.Raycast(ray, out RaycastHit hit, 10f))
            {
                for (int i = 0; i < _relayMarkerTransforms.Length; i++)
                {
                    if (_relayMarkerTransforms[i] != null && hit.transform == _relayMarkerTransforms[i])
                    {
                        StepRelayNodeClick(i);
                        return true;
                    }
                }

                // Do not start globe drag if the click targeted a spatial HUD Canvas panel
                if (hit.transform.GetComponentInParent<Canvas>() != null)
                {
                    return true;
                }
            }

            return false;
        }

        private void StepOrbitalDriftPhysics(float dt)
        {
            _orbitalPhaseDeg = (_orbitalPhaseDeg + orbitalAngularSpeedDegPerSec * dt) % 360f;

            // DUSK-4 orbits along the inclined track around the hologram globe
            if (_landerMarker != null)
            {
                float rad = _orbitalPhaseDeg * Mathf.Deg2Rad;
                const float orbitRadius = 0.68f;
                _landerMarker.localPosition = new Vector3(Mathf.Cos(rad) * orbitRadius, 0f, Mathf.Sin(rad) * orbitRadius);
                _landerMarker.localRotation = Quaternion.Euler(0f, -_orbitalPhaseDeg, 0f);
            }

            // Smooth residual inertial drift + damped user flick momentum
            if (lunarGlobeRoot != null && !_leftGrabbing && !_rightGrabbing && !_desktopDragging && !_externalXriGrabActive)
            {
                lunarGlobeRoot.Rotate(Vector3.up, _currentYawDriftDegPerSec * dt, Space.World);

                if (_angularVelocityDeg.sqrMagnitude > 0.01f)
                {
                    lunarGlobeRoot.Rotate(Vector3.up, _angularVelocityDeg.y * dt, Space.World);
                    lunarGlobeRoot.Rotate(Vector3.right, _angularVelocityDeg.x * dt, Space.World);
                    _angularVelocityDeg = Vector3.Lerp(_angularVelocityDeg, Vector3.zero, Mathf.Clamp01(driftDampingPerSecond * 4f * dt));
                }
            }

            // Gently pulse aligning relay markers
            for (int i = 0; i < _relays.Length; i++)
            {
                if (_relayMarkerTransforms[i] != null)
                {
                    float pulse = _relays[i].state == FarsideRelayAlignmentState.Aligning
                        ? 1f + 0.25f * Mathf.Sin(Time.time * 8f)
                        : (_relays[i].state == FarsideRelayAlignmentState.Online ? 1.15f : 1f);
                    _relayMarkerTransforms[i].localScale = Vector3.one * (0.048f * pulse);
                }
            }
        }

        private void UpdateGlobeTransformAndShader(float dt)
        {
            if (lunarGlobeRoot != null)
            {
                _currentScale = Mathf.Lerp(_currentScale, _targetScale, Mathf.Clamp01(modeTransitionSpeed * dt));
                lunarGlobeRoot.localScale = Vector3.one * _currentScale;

                if (xrCamera != null && !_externalXriGrabActive)
                {
                    Vector3 anchorForward = Vector3.ProjectOnPlane(xrCamera.transform.forward, Vector3.up);
                    if (anchorForward.sqrMagnitude < 0.001f) anchorForward = Vector3.forward;
                    anchorForward.Normalize();

                    Vector3 targetOffset = currentSpaceMode == FarsideSpaceMode.SharedSpace
                        ? sharedSpaceGlobeOffset
                        : fullSpaceGlobeOffset;

                    Quaternion yawRot = Quaternion.LookRotation(anchorForward, Vector3.up);
                    Vector3 desiredPos = xrCamera.transform.position + yawRot * targetOffset;

                    // Smoothly glide on Space Mode transitions; otherwise keep globe anchored unless user walks far away
                    bool modeTransitionActive = _modeRepositionTimer > 0f;
                    if (modeTransitionActive)
                    {
                        _modeRepositionTimer = Mathf.Max(0f, _modeRepositionTimer - dt);
                    }

                    float followRate = modeTransitionActive
                        ? modeTransitionSpeed
                        : (currentSpaceMode == FarsideSpaceMode.SharedSpace ? 1.5f : 2.2f);
                    if (modeTransitionActive || Vector3.Distance(lunarGlobeRoot.position, desiredPos) > 0.85f)
                    {
                        lunarGlobeRoot.position = Vector3.Lerp(lunarGlobeRoot.position, desiredPos, Mathf.Clamp01(followRate * dt));
                    }
                }
            }

            if (_globeMaterialInstance != null)
            {
                float lockRatio = CountOnlineRelays() / 3f;
                bool inBlackout = IsInFarsideShadowArc(_orbitalPhaseDeg) && !AllRelaysOnline;
                _globeMaterialInstance.SetFloat(PropRelayLockRatio, lockRatio);
                _globeMaterialInstance.SetFloat(PropBlackoutAmount, inBlackout ? 0.85f : 0.15f);
                _globeMaterialInstance.SetFloat(PropGlobalOpacity, currentSpaceMode == FarsideSpaceMode.SharedSpace ? 0.82f : 0.94f);
                _globeMaterialInstance.SetVector(PropSunDirection, new Vector4(0.75f, 0.28f, -0.59f, 0f));
            }
        }

        private void ApplySpaceModeVisuals(FarsideSpaceMode mode, bool immediate)
        {
            bool isFullSpace = mode == FarsideSpaceMode.FullSpace;

            if (fullSpaceStarfieldRoot != null)
            {
                fullSpaceStarfieldRoot.SetActive(isFullSpace);
            }

            if (xrCamera != null)
            {
                if (isFullSpace)
                {
                    xrCamera.clearFlags = RenderSettings.skybox != null ? CameraClearFlags.Skybox : CameraClearFlags.SolidColor;
                    xrCamera.backgroundColor = fullSpaceBackdropColor;
                }
                else
                {
                    // Transparent clear color enables PICO OS 6 Shared Space passthrough backdrop
                    xrCamera.clearFlags = CameraClearFlags.SolidColor;
                    xrCamera.backgroundColor = new Color(0f, 0f, 0f, 0f);
                }
            }

            if (immediate && lunarGlobeRoot != null)
            {
                _currentScale = _targetScale;
                lunarGlobeRoot.localScale = Vector3.one * _currentScale;
                Vector3 offset = isFullSpace ? fullSpaceGlobeOffset : sharedSpaceGlobeOffset;
                lunarGlobeRoot.position = xrCamera != null
                    ? xrCamera.transform.position + offset
                    : offset;
            }
        }

        private void RefreshTelemetrySnapshot()
        {
            int online = CountOnlineRelays();
            bool inShadowArc = IsInFarsideShadowArc(_orbitalPhaseDeg);
            bool blackout = inShadowArc && online < _relays.Length;

            float snrDb = blackout
                ? -14.2f + online * 6.5f
                : 12.6f + online * 5.2f;

            _telemetry = new FarsideOrbitalTelemetry
            {
                missionCode = "SELENE-09",
                landerCallsign = "DUSK-4 / FARSIDE-1",
                outpostName = "Outpost 04 Aitken-Ridge (46.8°S)",
                orbitAltitudeKm = baseOrbitAltitudeKm + Mathf.Sin(_orbitalPhaseDeg * Mathf.Deg2Rad) * 1.8f,
                orbitalPhaseDeg = _orbitalPhaseDeg,
                yawDriftDegPerSec = _currentYawDriftDegPerSec,
                propellantPct = propellantRemainingPct,
                commsSnrDb = snrDb,
                inFarsideBlackout = blackout,
                onlineRelayCount = online,
                requiredRelayCount = _relays.Length,
                spaceMode = currentSpaceMode
            };
        }

        private void AlignFirstIncompleteRelay(float deltaProgress)
        {
            for (int i = 0; i < _relays.Length; i++)
            {
                if (_relays[i].state != FarsideRelayAlignmentState.Online)
                {
                    AdvanceRelayAlignment(i, deltaProgress);
                    return;
                }
            }
        }

        private int CountOnlineRelays()
        {
            int count = 0;
            for (int i = 0; i < _relays.Length; i++)
            {
                if (_relays[i].state == FarsideRelayAlignmentState.Online)
                {
                    count++;
                }
            }
            return count;
        }

        private void UpdateRelayMarkerVisual(int index)
        {
            if (index < 0 || index >= _relayMaterialInstances.Length || _relayMaterialInstances[index] == null)
            {
                return;
            }

            Color col;
            switch (_relays[index].state)
            {
                case FarsideRelayAlignmentState.Online:
                    col = new Color(0.13f, 0.88f, 0.72f, 1f); // Locked teal-cyan
                    break;
                case FarsideRelayAlignmentState.Aligning:
                    col = new Color(0.96f, 0.62f, 0.04f, 1f); // Amber harmonic align
                    break;
                default:
                    col = new Color(0.94f, 0.27f, 0.27f, 1f); // Offline crimson
                    break;
            }

            _relayMaterialInstances[index].color = col;
        }

        private static bool IsInFarsideShadowArc(float phaseDeg)
        {
            // Moon farside radio-occultation sector: 125°..245° behind Earth-Moon line
            return phaseDeg >= 125f && phaseDeg <= 245f;
        }

        private static bool ReadGrabOrPinch(XRInputDevice device)
        {
            if (!device.isValid)
            {
                return false;
            }

            if (device.TryGetFeatureValue(XRCommonUsages.gripButton, out bool grip) && grip)
            {
                return true;
            }

            if (device.TryGetFeatureValue(XRCommonUsages.trigger, out float triggerVal) && triggerVal > 0.72f)
            {
                return true;
            }

            return false;
        }

        private static void SendControllerHaptics(XRNode node, float amplitude, float durationSeconds)
        {
            XRInputDevice device = InputDevices.GetDeviceAtXRNode(node);
            if (!device.isValid)
            {
                return;
            }

            if (device.TryGetHapticCapabilities(out HapticCapabilities caps) && caps.supportsImpulse)
            {
                device.SendHapticImpulse(0u, Mathf.Clamp01(amplitude), Mathf.Max(0.01f, durationSeconds));
            }
        }

        private static Vector3 LatLonToUnitSphere(Vector2 latLonDeg)
        {
            float latRad = latLonDeg.x * Mathf.Deg2Rad;
            float lonRad = latLonDeg.y * Mathf.Deg2Rad;
            float cosLat = Mathf.Cos(latRad);
            return new Vector3(
                cosLat * Mathf.Sin(lonRad),
                Mathf.Sin(latRad),
                cosLat * Mathf.Cos(lonRad));
        }

        private static void ApplyUnlitTint(Renderer rend, Color color, List<Material> ownerList)
        {
            if (rend == null) return;
            Shader s = Shader.Find("Sprites/Default") ?? Shader.Find("Unlit/Color");
            if (s != null)
            {
                Material mat = new Material(s) { color = color };
                ownerList?.Add(mat);
                rend.sharedMaterial = mat;
            }
        }

        private static void DestroyColliderIfPresent(GameObject obj)
        {
            Collider col = obj.GetComponent<Collider>();
            if (col != null)
            {
                Destroy(col);
            }
        }
    }
}
