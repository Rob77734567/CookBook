pragma Singleton

import QtQuick

QtObject {

    // Основные цвета

    readonly property color background: "#F6F5F0"
    readonly property color surface: "#FFFFFF"
    readonly property color surfaceAlt: "#E6EAE2"

    // Акцентные цвета

    readonly property color primary: "#41634B"
    readonly property color primaryHover: "#35543E"
    readonly property color primaryPressed: "#294532"
    readonly property color primaryLight: "#DCE9D6"

    // Боковое меню

    readonly property color sidebar: "#26332B"
    readonly property color sidebarHover: "#35483A"
    readonly property color sidebarActive: "#41634B"
    readonly property color sidebarText: "#FFFFFF"
    readonly property color sidebarMuted: "#AAB9AE"

    // Текст

    readonly property color textPrimary: "#25332A"
    readonly property color textSecondary: "#747D73"
    readonly property color textMuted: "#929A90"
    readonly property color textOnPrimary: "#FFFFFF"

    // Границы

    readonly property color border: "#E1E5DE"
    readonly property color borderActive: "#41634B"

    // Состояния

    readonly property color success: "#3D8054"
    readonly property color successLight: "#E2F0E5"

    readonly property color warning: "#B98532"
    readonly property color warningLight: "#FFF1D8"

    readonly property color danger: "#D95765"
    readonly property color dangerHover: "#C34855"
    readonly property color dangerLight: "#FCE8EB"

    readonly property color disabled: "#D5DAD3"

    // Уровни сложности

    readonly property color easy: "#3D8054"
    readonly property color medium: "#B98532"
    readonly property color hard: "#D95765"

    // Шрифты

    readonly property string fontFamily: "Segoe UI"

    readonly property int fontCaption: 11
    readonly property int fontSmall: 12
    readonly property int fontBody: 14
    readonly property int fontMedium: 16
    readonly property int fontSubtitle: 18
    readonly property int fontTitle: 24
    readonly property int fontHeading: 32
    readonly property int fontDisplay: 40

    // Отступы

    readonly property int spacingXs: 4
    readonly property int spacingSm: 8
    readonly property int spacingMd: 12
    readonly property int spacingLg: 16
    readonly property int spacingXl: 24
    readonly property int spacingXxl: 32

    // Скругления

    readonly property int radiusSmall: 6
    readonly property int radiusMedium: 10
    readonly property int radiusLarge: 16
    readonly property int radiusXLarge: 24

    // Размеры элементов

    readonly property int sidebarWidth: 230
    readonly property int sidebarCollapsedWidth: 72

    readonly property int buttonHeight: 42
    readonly property int inputHeight: 44

    readonly property int iconSmall: 16
    readonly property int iconMedium: 20
    readonly property int iconLarge: 24

    readonly property int cardWidth: 280
    readonly property int cardHeight: 320
    readonly property int cardImageHeight: 160

    readonly property int pageMargin: 28

    // Анимации, миллисекунды

    readonly property int animationFast: 100
    readonly property int animationNormal: 180
    readonly property int animationSlow: 250

    // Вспомогательные функции

    function difficultyColor(difficulty) {
        switch (difficulty) {
        case "Легко":
            return easy
        case "Средне":
            return medium
        case "Сложно":
            return hard
        default:
            return textSecondary
        }
    }

    function difficultyBackground(difficulty) {
        switch (difficulty) {
        case "Легко":
            return successLight
        case "Средне":
            return warningLight
        case "Сложно":
            return dangerLight
        default:
            return surfaceAlt
        }
    }
}