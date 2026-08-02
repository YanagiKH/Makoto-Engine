using System;
using System.Runtime.InteropServices;
using MakotoEngine;
using UnityEngine;

[DisallowMultipleComponent]
[RequireComponent(typeof(CapsuleCollider))]
public sealed class MakotoCharacterController : MonoBehaviour
{
    [Header("Input")]
    public Vector2 Move;
    public bool Run;
    public bool Crouch;
    public bool JumpQueued;

    [Header("Collision")]
    public LayerMask CollisionLayers = ~0;
    public QueryTriggerInteraction TriggerInteraction = QueryTriggerInteraction.Ignore;

    [Header("Animation output")]
    public Animator Animator;
    public Transform VisualRoot;

    private readonly Collider[] _overlaps = new Collider[32];
    private readonly RaycastHit[] _sweepHits = new RaycastHit[32];
    private CharacterMotor _motor;
    private CapsuleCollider _capsule;
    private SweepCapsuleCallback _sweepCallback;
    private OverlapCapsuleCallback _overlapCallback;
    private WorldCallbacks _world;
    private Vector3 _visualRootBasePosition;

    private void Awake()
    {
        _capsule = GetComponent<CapsuleCollider>();
        MotorConfig config = MotorConfig.Default;
        config.Capsule.Radius = _capsule.radius * MaxHorizontalScale();
        config.Capsule.Height = Mathf.Max(_capsule.height * transform.lossyScale.y,
                                          config.Capsule.Radius * 2.0F);
        _motor = new CharacterMotor(config);
        _motor.Teleport(ToMakoto(CapsuleCenter()));
        if (VisualRoot != null)
        {
            _visualRootBasePosition = VisualRoot.localPosition;
        }

        _sweepCallback = SweepCapsule;
        _overlapCallback = OverlapCapsule;
        _world = new WorldCallbacks
        {
            UserData = IntPtr.Zero,
            SweepCapsule = _sweepCallback,
            OverlapCapsule = _overlapCallback,
        };
    }

    private void FixedUpdate()
    {
        Vector3 worldMove = transform.forward * Move.y + transform.right * Move.x;
        MotorInput input = new MotorInput
        {
            Move = ToMakoto(Vector3.ClampMagnitude(worldMove, 1.0F)),
            Run = Run ? (byte)1 : (byte)0,
            Crouch = Crouch ? (byte)1 : (byte)0,
            JumpPressed = JumpQueued ? (byte)1 : (byte)0,
        };
        JumpQueued = false;

        MotorSnapshot frame = _motor.Update(in _world, in input, Time.fixedDeltaTime);
        Vector3 center = ToUnity(frame.Position);
        transform.position = center - transform.TransformVector(_capsule.center);
        ApplyAnimation(frame);
    }

    public void AddImpulse(Vector3 impulse) => _motor.AddImpulse(ToMakoto(impulse));

    public void ReceiveHit(Vector3 impulse, float reactionSeconds = -1.0F) =>
        _motor.ReceiveHit(ToMakoto(impulse), reactionSeconds);

    private SweepHit SweepCapsule(IntPtr userData, Capsule capsule, Vec3 position,
                                  Vec3 direction, float distance)
    {
        _ = userData;
        Vector3 center = ToUnity(position);
        Vector3 axis = Vector3.up * Mathf.Max(0.0F, capsule.Height * 0.5F - capsule.Radius);
        Vector3 castDirection = ToUnity(direction);
        int count = Physics.CapsuleCastNonAlloc(center + axis, center - axis, capsule.Radius,
                                                castDirection, _sweepHits, distance,
                                                CollisionLayers, TriggerInteraction);
        float nearestDistance = float.PositiveInfinity;
        RaycastHit nearest = default;
        for (int i = 0; i < count; ++i)
        {
            if (_sweepHits[i].collider == _capsule || _sweepHits[i].distance >= nearestDistance)
            {
                continue;
            }
            nearestDistance = _sweepHits[i].distance;
            nearest = _sweepHits[i];
        }
        if (float.IsPositiveInfinity(nearestDistance))
        {
            return default;
        }
        return new SweepHit
        {
            Hit = 1,
            Distance = nearest.distance,
            Point = ToMakoto(nearest.point),
            Normal = ToMakoto(nearest.normal),
            ColliderId = unchecked((ulong)nearest.collider.GetInstanceID()),
        };
    }

    private uint OverlapCapsule(IntPtr userData, Capsule capsule, Vec3 position,
                                IntPtr results, uint capacity)
    {
        _ = userData;
        Vector3 center = ToUnity(position);
        Vector3 axis = Vector3.up * Mathf.Max(0.0F, capsule.Height * 0.5F - capsule.Radius);
        int count = Physics.OverlapCapsuleNonAlloc(center + axis, center - axis, capsule.Radius,
                                                   _overlaps, CollisionLayers,
                                                   TriggerInteraction);
        uint written = 0;
        int stride = Marshal.SizeOf<Penetration>();
        Vector3 candidateTransformPosition = center - transform.TransformVector(_capsule.center);
        for (int i = 0; i < count && written < capacity; ++i)
        {
            Collider other = _overlaps[i];
            if (other == null || other == _capsule)
            {
                continue;
            }
            if (!Physics.ComputePenetration(_capsule, candidateTransformPosition,
                                            transform.rotation, other, other.transform.position,
                                            other.transform.rotation, out Vector3 direction,
                                            out float depth))
            {
                continue;
            }
            Penetration penetration = new Penetration
            {
                Direction = ToMakoto(direction),
                Depth = depth,
                ColliderId = unchecked((ulong)other.GetInstanceID()),
            };
            Marshal.StructureToPtr(penetration, IntPtr.Add(results, (int)written * stride), false);
            ++written;
        }
        return written;
    }

    private void ApplyAnimation(MotorSnapshot frame)
    {
        if (VisualRoot != null)
        {
            VisualRoot.localPosition = _visualRootBasePosition +
                                       Vector3.up * frame.Animation.VisualHeightOffset;
        }
        if (Animator == null)
        {
            return;
        }
        Animator.SetFloat("Speed", frame.Animation.LocomotionSpeed);
        Animator.SetFloat("VerticalSpeed", frame.Animation.VerticalSpeed);
        Animator.SetFloat("Grounded", frame.Animation.GroundedWeight);
        Animator.SetFloat("Stairs", frame.Animation.StairWeight);
        Animator.SetFloat("StairDirection", frame.Animation.StairDirection);
        Animator.SetFloat("StridePhase", frame.Animation.StridePhase);
        Animator.SetInteger("MotionState", (int)frame.State);
    }

    private Vector3 CapsuleCenter() => transform.TransformPoint(_capsule.center);

    private float MaxHorizontalScale() =>
        Mathf.Max(Mathf.Abs(transform.lossyScale.x), Mathf.Abs(transform.lossyScale.z));

    private static Vec3 ToMakoto(Vector3 value) => new Vec3(value.x, value.y, value.z);
    private static Vector3 ToUnity(Vec3 value) => new Vector3(value.X, value.Y, value.Z);

    private void OnDestroy()
    {
        _motor?.Dispose();
        _motor = null;
    }
}
