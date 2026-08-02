using System;
using System.Runtime.InteropServices;

namespace MakotoEngine
{
    public enum Result : int
    {
        Ok = 0,
        InvalidArgument = 1,
        InvalidConfig = 2,
        OutOfMemory = 3,
        Callback = 4,
        Internal = 5,
    }

    public enum MotionState : int
    {
        Idle = 0,
        Walk = 1,
        Run = 2,
        Crouch = 3,
        Jump = 4,
        Fall = 5,
        Land = 6,
        HitReact = 7,
        StairUp = 8,
        StairDown = 9,
    }

    [Flags]
    public enum MotionEvents : uint
    {
        None = 0,
        Jumped = 1U << 0,
        Landed = 1U << 1,
        SteppedUp = 1U << 2,
        SteppedDown = 1U << 3,
        HitStarted = 1U << 4,
        Depenetrated = 1U << 5,
    }

    [StructLayout(LayoutKind.Sequential)]
    public struct Vec3
    {
        public float X;
        public float Y;
        public float Z;

        public Vec3(float x, float y, float z)
        {
            X = x;
            Y = y;
            Z = z;
        }
    }

    [StructLayout(LayoutKind.Sequential)]
    public struct Capsule
    {
        public float Radius;
        public float Height;
    }

    [StructLayout(LayoutKind.Sequential)]
    public struct SweepHit
    {
        public byte Hit;
        public float Distance;
        public Vec3 Point;
        public Vec3 Normal;
        public ulong ColliderId;
    }

    [StructLayout(LayoutKind.Sequential)]
    public struct Penetration
    {
        public Vec3 Direction;
        public float Depth;
        public ulong ColliderId;
    }

    [StructLayout(LayoutKind.Sequential)]
    public struct MotorConfig
    {
        public Capsule Capsule;
        public float WalkSpeed;
        public float RunSpeed;
        public float CrouchSpeed;
        public float GroundAcceleration;
        public float GroundDeceleration;
        public float AirAcceleration;
        public float AirControl;
        public float Gravity;
        public float TerminalVelocity;
        public float JumpSpeed;
        public float MaxStepHeight;
        public float StepSearchOvershoot;
        public float StepDownProbe;
        public float GroundSnapDistance;
        public float MaxSlopeDegrees;
        public float SkinWidth;
        public float MinMoveDistance;
        public float MaxSubstepDistance;
        public float LandingStateDuration;
        public float HitReactDuration;
        public float StairVisualSmoothing;
        public uint MaxSweepIterations;
        public uint MaxDepenetrationIterations;
        public uint MaxSubsteps;

        public static MotorConfig Default => Native.MotorConfigDefault();
    }

    [StructLayout(LayoutKind.Sequential)]
    public struct MotorInput
    {
        public Vec3 Move;
        public byte Run;
        public byte Crouch;
        public byte JumpPressed;
    }

    [StructLayout(LayoutKind.Sequential)]
    public struct AnimationFrame
    {
        public float LocomotionSpeed;
        public float VerticalSpeed;
        public float GroundedWeight;
        public float StairWeight;
        public float StairDirection;
        public float StridePhase;
        public float VisualHeightOffset;
    }

    [StructLayout(LayoutKind.Sequential)]
    public struct MotorSnapshot
    {
        public Vec3 Position;
        public Vec3 Velocity;
        public Vec3 GroundNormal;
        public MotionState State;
        public AnimationFrame Animation;
        public MotionEvents Events;
        public byte Grounded;
        public byte OnStairs;
    }

    [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
    public delegate SweepHit SweepCapsuleCallback(
        IntPtr userData, Capsule capsule, Vec3 position, Vec3 direction, float distance);

    [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
    public delegate uint OverlapCapsuleCallback(
        IntPtr userData, Capsule capsule, Vec3 position, IntPtr results, uint capacity);

    [StructLayout(LayoutKind.Sequential)]
    public struct WorldCallbacks
    {
        public IntPtr UserData;
        public SweepCapsuleCallback SweepCapsule;
        public OverlapCapsuleCallback OverlapCapsule;
    }

    internal static class Native
    {
        private const string Library = "makoto_engine";

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl, EntryPoint = "makoto_version_string")]
        internal static extern IntPtr VersionString();

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl, EntryPoint = "makoto_abi_version")]
        internal static extern uint AbiVersion();

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl, EntryPoint = "makoto_last_error")]
        internal static extern IntPtr LastError();

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl, EntryPoint = "makoto_motor_config_default")]
        internal static extern MotorConfig MotorConfigDefault();

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl, EntryPoint = "makoto_motor_create")]
        internal static extern Result MotorCreate(in MotorConfig config, out IntPtr motor);

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl, EntryPoint = "makoto_motor_destroy")]
        internal static extern void MotorDestroy(IntPtr motor);

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl, EntryPoint = "makoto_motor_set_config")]
        internal static extern Result MotorSetConfig(IntPtr motor, in MotorConfig config);

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl, EntryPoint = "makoto_motor_teleport")]
        internal static extern Result MotorTeleport(IntPtr motor, Vec3 position, byte clearVelocity);

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl, EntryPoint = "makoto_motor_set_velocity")]
        internal static extern Result MotorSetVelocity(IntPtr motor, Vec3 velocity);

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl, EntryPoint = "makoto_motor_add_impulse")]
        internal static extern Result MotorAddImpulse(IntPtr motor, Vec3 impulse);

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl, EntryPoint = "makoto_motor_receive_hit")]
        internal static extern Result MotorReceiveHit(IntPtr motor, Vec3 impulse, float reactionSeconds);

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl, EntryPoint = "makoto_motor_update")]
        internal static extern Result MotorUpdate(
            IntPtr motor, in WorldCallbacks world, in MotorInput input, float deltaSeconds);

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl, EntryPoint = "makoto_motor_get_snapshot")]
        internal static extern Result MotorGetSnapshot(IntPtr motor, out MotorSnapshot snapshot);
    }

    public sealed class CharacterMotor : IDisposable
    {
        private IntPtr _handle;

        public CharacterMotor(MotorConfig? configuration = null)
        {
            MotorConfig config = configuration ?? MotorConfig.Default;
            ThrowIfFailed(Native.MotorCreate(in config, out _handle));
        }

        ~CharacterMotor()
        {
            Dispose(false);
        }

        public static string Version => Marshal.PtrToStringAnsi(Native.VersionString()) ?? "unknown";
        public static uint AbiVersion => Native.AbiVersion();

        public MotorSnapshot Snapshot
        {
            get
            {
                EnsureAlive();
                ThrowIfFailed(Native.MotorGetSnapshot(_handle, out MotorSnapshot snapshot));
                return snapshot;
            }
        }

        public void SetConfig(MotorConfig config)
        {
            EnsureAlive();
            ThrowIfFailed(Native.MotorSetConfig(_handle, in config));
        }

        public void Teleport(Vec3 position, bool clearVelocity = true)
        {
            EnsureAlive();
            ThrowIfFailed(Native.MotorTeleport(_handle, position, clearVelocity ? (byte)1 : (byte)0));
        }

        public void SetVelocity(Vec3 velocity)
        {
            EnsureAlive();
            ThrowIfFailed(Native.MotorSetVelocity(_handle, velocity));
        }

        public void AddImpulse(Vec3 impulse)
        {
            EnsureAlive();
            ThrowIfFailed(Native.MotorAddImpulse(_handle, impulse));
        }

        public void ReceiveHit(Vec3 impulse, float reactionSeconds = -1.0F)
        {
            EnsureAlive();
            ThrowIfFailed(Native.MotorReceiveHit(_handle, impulse, reactionSeconds));
        }

        public MotorSnapshot Update(in WorldCallbacks world, in MotorInput input, float deltaSeconds)
        {
            EnsureAlive();
            ThrowIfFailed(Native.MotorUpdate(_handle, in world, in input, deltaSeconds));
            GC.KeepAlive(world.SweepCapsule);
            GC.KeepAlive(world.OverlapCapsule);
            return Snapshot;
        }

        public void Dispose()
        {
            Dispose(true);
            GC.SuppressFinalize(this);
        }

        private void Dispose(bool disposing)
        {
            _ = disposing;
            if (_handle != IntPtr.Zero)
            {
                Native.MotorDestroy(_handle);
                _handle = IntPtr.Zero;
            }
        }

        private void EnsureAlive()
        {
            if (_handle == IntPtr.Zero)
            {
                throw new ObjectDisposedException(nameof(CharacterMotor));
            }
        }

        private static void ThrowIfFailed(Result result)
        {
            if (result == Result.Ok)
            {
                return;
            }
            string detail = Marshal.PtrToStringAnsi(Native.LastError()) ?? "No error detail";
            throw new InvalidOperationException($"Makoto Engine error {result}: {detail}");
        }
    }
}

