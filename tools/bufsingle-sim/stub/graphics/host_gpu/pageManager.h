#pragma once
namespace Libs::Graphics {
enum class ProtectDrainReason : unsigned char { Submit, ReadbackSubmit, Fault, GuestWrite, GuestSignal, Mapping, ToggleOff, SynchronousProtection, Count };
void DrainProtectionHelper(ProtectDrainReason reason);
}
