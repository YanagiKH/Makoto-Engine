# Unity integration

1. Copy `MakotoEngine.cs` and `MakotoCharacterController.cs` into the project.
2. Copy the native library into `Assets/Plugins/x86_64/`:
   - Windows: `makoto_engine.dll`
   - Linux: `libmakoto_engine.so`
3. Add `MakotoCharacterController` to a GameObject with a vertical `CapsuleCollider`.
4. Feed `Move`, `Run`, `Crouch`, and `JumpQueued` from Unity's Input System.
5. Create the documented Animator parameters or replace `ApplyAnimation` with the project's
   animation graph bridge.

The supplied driver uses Unity capsule casts and penetration vectors while ignoring the character's
own collider. Run it from `FixedUpdate` so collision queries and the motor use the same timestep.
