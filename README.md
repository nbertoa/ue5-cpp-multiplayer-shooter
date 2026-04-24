# UE5 C++ Multiplayer Shooter

A multiplayer first-person shooter built from scratch in **Unreal Engine 5** with **C++**. The project covers the full stack of a competitive online shooter: session management via Steam, a complete weapon system with three firing paths, server-side rewind lag compensation, a match lifecycle with warmup and cooldown phases, and a buff/pickup system — all without relying on Blueprint for gameplay logic.

---

## Features

### Multiplayer Sessions Plugin
A self-contained `GameInstanceSubsystem` that wraps Unreal's Online Session Interface and exposes a clean delegate-based API to the lobby UI. Handles session creation, search, join, destruction, and mid-game join synchronization. Supports both Steam and the NULL subsystem (LAN).

### Weapon System
Three firing paths share a common `AWeapon` base class:
- **Hit-scan** — instant line trace with beam particle, optional scatter sphere
- **Projectile** — replicated or non-replicated actors driven by `UProjectileMovementComponent`
- **Shotgun** — multiple simultaneous traces accumulated into a single damage call per target

Seven weapon types: Assault Rifle, Rocket Launcher, Pistol, SMG, Shotgun, Sniper Rifle, Grenade Launcher. Each carries its own crosshair textures, zoom FOV, fire delay, and scatter parameters.

### Server-Side Rewind (Lag Compensation)
`ULagCompensationComponent` maintains a rolling frame history (up to 4 seconds) of all 18 hit-box positions on every character. When a client reports a hit, it sends the server-time of the shot; the component rewinds the target to that moment, performs a server-side trace or projectile path prediction, and applies damage only if the hit is confirmed. This corrects the visual discrepancy caused by network latency without giving clients authority over damage.

### Ammo — Client-Side Prediction
`AWeapon` uses a `Sequence` counter to track in-flight server requests. The client decrements ammo immediately on fire and reconciles against the server's authoritative value when `ClientUpdateAmmo` arrives, preventing visual rubber-banding on the ammo counter.

### Combat Component
`UCombatComponent` drives all combat state: equipping and swapping weapons, reloading (including shotgun shell-by-shell), grenade throwing, crosshair spread calculation, and FOV interpolation during ADS. Fire validation uses `WithValidation` to detect fire-rate manipulation.

### Buff System
`UBuffComponent` provides time-limited temporary boosts: health regen, shield replenish, speed buff, and jump buff. All boosts are multicast so every client sees the correct `CharacterMovement` values.

### Pickup System
`APickup` base class with a deferred overlap (0.25s timer) to prevent self-pickup on spawn and a randomised respawn cycle via `APickupSpawnPoint`. Subtypes: Health, Shield, Speed, Jump, Ammo.

### Match Lifecycle
`ABlasterGameMode` drives three phases — WaitingToStart (warmup), InProgress, and Cooldown — using a single server-side countdown. `ABlasterPlayerController` syncs the clock to clients via an RTT-corrected `ClientServerDelta`. Mid-game joins are handled by `ServerCheckMatchState` + `ClientJoinMidgame`.

### HUD
Fully C++-driven HUD with lazy initialisation: values are cached during startup and flushed to the overlay once `UCharacterOverlay` is ready. Includes health/shield bars, ammo counters, grenade count, match timer, high-ping warning animation, scrolling kill feed, and an end-of-match announcement with winner text.

### Animation
`UBlasterAnimInstance` computes strafing yaw offset, lean, aim offset (AO_Yaw / AO_Pitch), FABRIK left-hand IK, and right-hand muzzle correction every frame. FABRIK and aim offsets are suppressed during reload, grenade throw, and weapon swap.

---

## Project Structure

```
Blaster/
├── Source/Blaster/
│   ├── BlasterComponents/   # CombatComponent, BuffComponent, LagCompensationComponent
│   ├── BlasterTypes/        # Enums: CombatState, TurningInPlace, Announcement strings
│   ├── Character/           # BlasterCharacter, BlasterAnimInstance
│   ├── GameMode/            # BlasterGameMode, LobbyGameMode
│   ├── GameState/           # BlasterGameState (top scorers replication)
│   ├── HUD/                 # BlasterHUD, CharacterOverlay, ElimAnnouncement, Announcement
│   ├── Interfaces/          # IInteractWithCrosshairsInterface
│   ├── Pickups/             # Pickup base + Health, Shield, Speed, Jump, Ammo
│   ├── PlayerController/    # BlasterPlayerController (clock sync, HUD, ping)
│   ├── PlayerState/         # BlasterPlayerState (score, defeats)
│   └── Weapon/              # Weapon hierarchy + projectiles + Casing
└── Plugins/
    └── MultiplayerSessions/ # Steam session plugin (Menu, Subsystem)
```

---

## Tech Stack

| Area | Details |
|------|---------|
| Engine | Unreal Engine 5 |
| Language | C++ (no Blueprint gameplay logic) |
| Networking | Unreal built-in replication + Steam OSS |
| Session management | Custom `GameInstanceSubsystem` plugin |
| Lag compensation | Server-side rewind with frame history |
| Physics | `UProjectileMovementComponent`, custom `URocketMovementComponent` |
| VFX | Niagara (trails, pickups, crown), Cascade (beam, muzzle, impact) |

---

## Based On

This project was developed following the **Unreal Engine 5 C++ Multiplayer Shooter** course by Stephen Ulibarri on Udemy.

---

## Links

- **Course:** [Unreal Engine 5 C++ Multiplayer Shooter — Udemy](https://www.udemy.com/course/unreal-engine-5-cpp-multiplayer-shooter/)
- **Demo:** [YouTube](https://www.youtube.com/watch?v=H35tU68dtyM)
- **Portfolio:** [nbertoa.wordpress.com](https://nbertoa.wordpress.com)
