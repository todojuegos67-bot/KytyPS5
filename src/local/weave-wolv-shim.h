#pragma once
// Wolverine (wolv-weave): la base wolv-base-v2 aun no tiene el lector Scout del fork de DevList1454.
// Mientras no se traiga, Scout::Running() es false y el weave se queda en modo 0 (nada cambia).
namespace Libs::Graphics::Scout {
inline bool Running() { return false; }
} // namespace Libs::Graphics::Scout
