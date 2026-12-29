#pragma once
// Forma External - Roblox 0.751.0.7511608 (version-dad5a61e875c45b3) offsets.
// Source: Credoxy 3.8.9 dump for version-dad5a61e875c45b3 + FormaModule client offsets.
#include <cstdint>

namespace Offsets
{
inline constexpr const char* ClientVersion = "version-dad5a61e875c45b3";

namespace FakeDataModel
{
inline constexpr uintptr_t Pointer = 0x940f410;
inline constexpr uintptr_t RealDataModel = 0x1f8;
} // namespace FakeDataModel

namespace VisualEngine
{
inline constexpr uintptr_t Pointer = 0x8e898f8;
inline constexpr uintptr_t ViewMatrix = 0x1b0;
inline constexpr uintptr_t Dimensions = 0xb10;
inline constexpr uintptr_t FakeDataModel = 0xaf0;
inline constexpr uintptr_t RenderView = 0xc50;
} // namespace VisualEngine

namespace DataModel
{
inline constexpr uintptr_t CreatorId = 0x198;
inline constexpr uintptr_t GameId = 0x1a0;
inline constexpr uintptr_t GameLoaded = 0x5e8;
inline constexpr uintptr_t JobId = 0x108;
inline constexpr uintptr_t PlaceId = 0x1a8;
inline constexpr uintptr_t PlaceVersion = 0x1c4;
inline constexpr uintptr_t Workspace = 0x168;
} // namespace DataModel

namespace Instance
{
inline constexpr uintptr_t ChildrenEnd = 0x8;
inline constexpr uintptr_t ChildrenStart = 0x70;
inline constexpr uintptr_t ChildrenStride = 0x10;
inline constexpr uintptr_t ClassDescriptor = 0x18;
inline constexpr uintptr_t ClassName = 0x8;
inline constexpr uintptr_t Name = 0x0;
inline constexpr uintptr_t NameContainer = 0x68;
inline constexpr uintptr_t Parent = 0x60;
} // namespace Instance

namespace Player
{
inline constexpr uintptr_t AccountAge = 0x394;
inline constexpr uintptr_t CameraMode = 0x3a8;
inline constexpr uintptr_t DisplayName = 0x120;
inline constexpr uintptr_t LocalPlayer = 0x118;
inline constexpr uintptr_t LocaleId = 0x790;
inline constexpr uintptr_t MaxZoomDistance = 0x3a0;
inline constexpr uintptr_t MinZoomDistance = 0x3a4;
inline constexpr uintptr_t ModelInstance = 0x2d0;
inline constexpr uintptr_t Mouse = 0x1390;
inline constexpr uintptr_t Team = 0x310;
inline constexpr uintptr_t TeamColor = 0x3ec;
inline constexpr uintptr_t UserId = 0xb8;
} // namespace Player

namespace Humanoid
{
inline constexpr uintptr_t AutoRotate = 0x1cd;
inline constexpr uintptr_t DisplayName = 0xa0;
inline constexpr uintptr_t Health = 0x184;
inline constexpr uintptr_t HipHeight = 0x188;
inline constexpr uintptr_t HumanoidRootPart = 0x460;
inline constexpr uintptr_t Jump = 0x1d4;
inline constexpr uintptr_t JumpHeight = 0x198;
inline constexpr uintptr_t JumpPower = 0x19c;
inline constexpr uintptr_t MaxHealth = 0x1a0;
inline constexpr uintptr_t MoveDirection = 0x134;
inline constexpr uintptr_t PlatformStand = 0x1d5;
inline constexpr uintptr_t Sit = 0x1d6;
inline constexpr uintptr_t UseJumpPower = 0x1d9;
inline constexpr uintptr_t Walkspeed = 0x1c8;
} // namespace Humanoid

namespace Primitive
{
inline constexpr uintptr_t AssemblyAngularVelocity = 0xec;
inline constexpr uintptr_t AssemblyLinearVelocity = 0xe0;
inline constexpr uintptr_t CFrame = 0xb0;
inline constexpr uintptr_t Flags = 0x51;
inline constexpr uintptr_t Material = 0x256;
inline constexpr uintptr_t Position = 0xd4;
inline constexpr uintptr_t Size = 0x1c4;
} // namespace Primitive

namespace PrimitiveFlags
{
inline constexpr uintptr_t Anchored = 0x40;
inline constexpr uintptr_t CanCollide = 0x4;
inline constexpr uintptr_t CanQuery = 0x20;
inline constexpr uintptr_t CanTouch = 0x10;
} // namespace PrimitiveFlags

namespace BasePart
{
inline constexpr uintptr_t Color3 = 0x12;
inline constexpr uintptr_t LocalTransparencyModifier = 0x110;
inline constexpr uintptr_t Primitive = 0x178;
inline constexpr uintptr_t Reflectance = 0xf4;
inline constexpr uintptr_t Transparency = 0x118;
} // namespace BasePart

namespace Camera
{
inline constexpr uintptr_t CameraSubject = 0xb0;
inline constexpr uintptr_t CameraType = 0x120;
inline constexpr uintptr_t CFrame = 0xc0;
inline constexpr uintptr_t FieldOfView = 0x128;
inline constexpr uintptr_t Position = 0xe4;
} // namespace Camera

namespace Workspace
{
inline constexpr uintptr_t CurrentCamera = 0x4d0;
inline constexpr uintptr_t DistributedGameTime = 0x4f0;
inline constexpr uintptr_t World = 0x430;
} // namespace Workspace

namespace World
{
inline constexpr uintptr_t FallenPartsDestroyHeight = 0x28c;
inline constexpr uintptr_t Gravity = 0x298;
} // namespace World

namespace Lighting
{
inline constexpr uintptr_t Ambient = 0xb8;
inline constexpr uintptr_t Brightness = 0x104;
inline constexpr uintptr_t ClockTime = 0xb0;
inline constexpr uintptr_t EnvironmentDiffuseScale = 0x108;
inline constexpr uintptr_t EnvironmentSpecularScale = 0x10c;
inline constexpr uintptr_t ExposureCompensation = 0x110;
inline constexpr uintptr_t FogColor = 0xdc;
inline constexpr uintptr_t FogEnd = 0x118;
inline constexpr uintptr_t FogStart = 0x11c;
inline constexpr uintptr_t GlobalShadows = 0x134;
inline constexpr uintptr_t OutdoorAmbient = 0xe8;
} // namespace Lighting

namespace TaskScheduler
{
inline constexpr uintptr_t MaxFPS = 0xb0;
inline constexpr uintptr_t Pointer = 0x939fa88;
} // namespace TaskScheduler

namespace Model
{
inline constexpr uintptr_t PrimaryPart = 0x258;
} // namespace Model

namespace Tool
{
inline constexpr uintptr_t TextureId = 0x358;
inline constexpr uintptr_t Tooltip = 0x460;
} // namespace Tool

namespace Sound
{
inline constexpr uintptr_t IsPlaying = 0x118;
inline constexpr uintptr_t Looped = 0x115;
inline constexpr uintptr_t PlaybackSpeed = 0xfc;
inline constexpr uintptr_t SoundId = 0xa0;
inline constexpr uintptr_t Volume = 0x110;
} // namespace Sound

namespace AnimationTrack
{
inline constexpr uintptr_t IsPlaying = 0xa68;
inline constexpr uintptr_t Looped = 0xcd;
inline constexpr uintptr_t Speed = 0xbc;
inline constexpr uintptr_t TimePosition = 0xc0;
} // namespace AnimationTrack

namespace Animator
{
inline constexpr uintptr_t ActiveAnimations = 0x940;
} // namespace Animator

namespace ModuleScript
{
inline constexpr uintptr_t ByteCode = 0x680;
inline constexpr uintptr_t GUID = 0xb8;
} // namespace ModuleScript

namespace Script
{
inline constexpr uintptr_t GUID = 0xb8;
inline constexpr uintptr_t Hash = 0x188;
} // namespace Script

namespace LocalScript
{
inline constexpr uintptr_t GUID = 0xb8;
inline constexpr uintptr_t Hash = 0x188;
} // namespace LocalScript

namespace Value
{
inline constexpr uintptr_t Value = 0xa0;
} // namespace Value

namespace ClickDetector
{
inline constexpr uintptr_t MaxActivationDistance = 0xd0;
} // namespace ClickDetector

namespace ProximityPrompt
{
inline constexpr uintptr_t ActionText = 0x98;
inline constexpr uintptr_t Enabled = 0x13e;
inline constexpr uintptr_t HoldDuration = 0x128;
inline constexpr uintptr_t KeyCode = 0xac;
inline constexpr uintptr_t MaxActivationDistance = 0x130;
inline constexpr uintptr_t ObjectText = 0xd8;
} // namespace ProximityPrompt

namespace Seat
{
inline constexpr uintptr_t Occupant = 0x200;
} // namespace Seat

namespace VehicleSeat
{
inline constexpr uintptr_t MaxSpeed = 0x208;
inline constexpr uintptr_t SteerFloat = 0x20c;
inline constexpr uintptr_t ThrottleFloat = 0x210;
inline constexpr uintptr_t Torque = 0x214;
inline constexpr uintptr_t TurnSpeed = 0x218;
} // namespace VehicleSeat

namespace Team
{
inline constexpr uintptr_t BrickColor = 0xa0;
} // namespace Team

namespace StatsItem
{
inline constexpr uintptr_t Value = 0x98;
} // namespace StatsItem

namespace Misc
{
inline constexpr uintptr_t Adornee = 0xd8;
inline constexpr uintptr_t AnimationId = 0xa8;
inline constexpr uintptr_t Value = 0xa0;
} // namespace Misc

namespace GuiObject
{
inline constexpr uintptr_t BackgroundColor3 = 0x2d8;
inline constexpr uintptr_t BackgroundTransparency = 0x2fc;
inline constexpr uintptr_t Position = 0x2a8;
inline constexpr uintptr_t Size = 0x2c8;
inline constexpr uintptr_t Text = 0xa38;
inline constexpr uintptr_t TextColor3 = 0xae8;
inline constexpr uintptr_t Visible = 0x345;
} // namespace GuiObject

namespace MeshPart
{
inline constexpr uintptr_t MeshId = 0x300;
inline constexpr uintptr_t Texture = 0x330;
} // namespace MeshPart

namespace SpecialMesh
{
inline constexpr uintptr_t MeshId = 0xd0;
inline constexpr uintptr_t Scale = 0xac;
} // namespace SpecialMesh

namespace Sky
{
inline constexpr uintptr_t MoonAngularSize = 0x22c;
inline constexpr uintptr_t StarCount = 0x230;
inline constexpr uintptr_t SunAngularSize = 0x234;
} // namespace Sky

namespace Terrain
{
inline constexpr uintptr_t WaterColor = 0x208;
inline constexpr uintptr_t WaterReflectance = 0x220;
inline constexpr uintptr_t WaterTransparency = 0x224;
} // namespace Terrain

namespace Atmosphere
{
inline constexpr uintptr_t Color = 0xa0;
inline constexpr uintptr_t Decay = 0xac;
inline constexpr uintptr_t Density = 0xb8;
inline constexpr uintptr_t Glare = 0xbc;
inline constexpr uintptr_t Haze = 0xc0;
} // namespace Atmosphere

namespace LuaVM
{
inline constexpr uintptr_t SetGC = 0x8;
inline constexpr uintptr_t collectgarbage = 0x21a2300; // unverified for 0.751.0.7511608
} // namespace LuaVM

namespace Luau
{
inline constexpr uintptr_t BoolType = 0x1;
inline constexpr uintptr_t NumberType = 0x3;
inline constexpr uintptr_t StringType = 0x5;
inline constexpr uintptr_t TableType = 0x6;
inline constexpr uintptr_t TStringData = 0x18;
inline constexpr uintptr_t TStringHash = 0x10;
inline constexpr uintptr_t TStringLen = 0x14;
inline constexpr uintptr_t TValueTag = 0xc;
} // namespace Luau

namespace TString
{
inline constexpr uintptr_t data = 0x18;
inline constexpr uintptr_t hash = 0x10;
inline constexpr uintptr_t len = 0x14;
} // namespace TString

namespace lua_State
{
inline constexpr uintptr_t base = 0x50;
inline constexpr uintptr_t ci = 0x80;
inline constexpr uintptr_t global = 0x78;
inline constexpr uintptr_t top = 0x48;
} // namespace lua_State

namespace global_State
{
inline constexpr uintptr_t mainthread = 0x408;
} // namespace global_State

namespace Closure
{
inline constexpr uintptr_t isC = 0x4;
inline constexpr uintptr_t proto = 0x10;
} // namespace Closure

namespace Proto
{
inline constexpr uintptr_t source = 0x50;
} // namespace Proto

namespace ByteCode
{
inline constexpr uintptr_t Pointer = 0x18;
inline constexpr uintptr_t Size = 0x28;
} // namespace ByteCode
} // namespace Offsets
