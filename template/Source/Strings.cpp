// @NAME@: Wörterbuch Englisch/Deutsch (Schlüssel, Englisch, Deutsch). Anleitung: PB Kit\I18N.md.
#include "PbI18n.h"

const pb::i18n::Table& pb::i18n::pluginStrings()
{
    static const Table table {
        { "param.mix", "Mix", "Mix" },
    };
    return table;
}
