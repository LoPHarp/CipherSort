pragma Singleton
import QtQuick

// Reading `revision` makes every binding that calls t() follow the language
QtObject {
    function t(key, a, b, c) { return i18n.revision >= 0 ? i18n.t(key, a, b, c) : "" }
    function size(bytes) { return i18n.revision >= 0 ? i18n.size(bytes) : "" }
    function decimal(n, digits) { return i18n.revision >= 0 ? i18n.decimal(n, digits) : "" }
    function number(n) { return i18n.revision >= 0 ? i18n.number(n) : "" }
}
