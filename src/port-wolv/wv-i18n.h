#ifndef EMULATOR_SRC_PORT_WOLV_WV_I18N_H_
#define EMULATOR_SRC_PORT_WOLV_WV_I18N_H_

// Marvel's Wolverine PC port: the menus' language. Every string is written in Spanish in the code and looked up in
// one table (wv-i18n.cpp); a string the table lacks stays Spanish.

#include <string>

namespace Port::I18n {

extern const char* const kMenuLanguages[];     // ids: es, en, pt, fr, it, de, ja, zh, ko, ru, pl
extern const char* const kMenuLanguageNames[]; // in their own script
extern const char* const kMenuLanguageLatin[]; // the same in Latin/Cyrillic letters (when no CJK font is loaded)
extern const int         kMenuLanguageCount;

void        SetLanguage(const std::string& id); // unknown: es
const char* Language();
const char* T(const char* es);                  // the current language's text
std::string DetectWindowsLanguage();            // the system language if the menu has it, else en
void        SetLanguageAuto(const std::string& id); // empty or "auto": the system language
bool        IsCjk(const char* id);              // ja / zh / ko: needs a CJK font
int         RowCount();                         // the table, for checks
const char* RowText(int row, int lang);

} // namespace Port::I18n

#endif // EMULATOR_SRC_PORT_WOLV_WV_I18N_H_
