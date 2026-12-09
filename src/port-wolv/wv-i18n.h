#ifndef EMULATOR_SRC_PORT_WOLV_WV_I18N_H_
#define EMULATOR_SRC_PORT_WOLV_WV_I18N_H_

// Marvel's Wolverine PC port: the menus' language. Every string is written in Spanish in the code and looked up in
// one table (wv-i18n.cpp); a string the table lacks stays Spanish.

#include <string>

namespace Port::I18n {

extern const char* const kMenuLanguages[];     // ids: es, en, pt, fr, it, de
extern const char* const kMenuLanguageNames[];
extern const int         kMenuLanguageCount;

void        SetLanguage(const std::string& id); // unknown: es
const char* Language();
const char* T(const char* es);                  // the current language's text
std::string DetectWindowsLanguage();            // es on a Spanish Windows, else en

} // namespace Port::I18n

#endif // EMULATOR_SRC_PORT_WOLV_WV_I18N_H_
