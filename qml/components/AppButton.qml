import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import CookBook

Button {
    id: control

    // Варианты оформления:
    // primary, secondary, outline, danger, ghost

    property string variant: "primary"

    property string iconText: ""
    property bool compact: false

    hoverEnabled: true

    implicitHeight: compact ? 34 : Theme.buttonHeight

    implicitWidth: Math.max(
        compact ? 34 : 100,
        contentItem.implicitWidth + leftPadding + rightPadding
    )

    leftPadding: compact ? 10 : 18
    rightPadding: compact ? 10 : 18

    topPadding: 8
    bottomPadding: 8

    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontBody
    font.weight: Font.DemiBold

    // Цвет фона

    readonly property color buttonColor: {
        if (!enabled)
            return Theme.disabled

        switch (variant) {

        case "secondary":
            return down
                    ? Theme.surfaceAlt
                    : hovered
                      ? Theme.surfaceAlt
                      : Theme.primaryLight

        case "outline":
            return down || hovered
                    ? Theme.primaryLight
                    : "transparent"

        case "danger":
            return down || hovered
                    ? Theme.dangerHover
                    : Theme.danger

        case "ghost":
            return down || hovered
                    ? Theme.surfaceAlt
                    : "transparent"

        default:
            return down
                    ? Theme.primaryPressed
                    : hovered
                      ? Theme.primaryHover
                      : Theme.primary
        }
    }

    // Цвет текста

    readonly property color foregroundColor: {
        if (!enabled)
            return Theme.textMuted

        switch (variant) {

        case "secondary":
        case "outline":
        case "ghost":
            return Theme.primary

        default:
            return Theme.textOnPrimary
        }
    }

    // Фон кнопки

    background: Rectangle {
        color: control.buttonColor

        radius: Theme.radiusMedium

        border.width: control.activeFocus
                      || control.variant === "outline"
                      ? 1 : 0

        border.color: !control.enabled
                      ? Theme.disabled
                      : Theme.borderActive

        Behavior on color {
            ColorAnimation {
                duration: Theme.animationFast
            }
        }
    }

    // Содержимое кнопки

    contentItem: RowLayout {
        spacing: Theme.spacingSm

        Label {
            visible: control.iconText.length > 0

            text: control.iconText

            font.family: Theme.fontFamily
            font.pixelSize: Theme.iconMedium

            color: control.foregroundColor

            Layout.alignment: Qt.AlignVCenter
        }

        Label {
            visible: control.text.length > 0

            text: control.text

            font: control.font
            color: control.foregroundColor

            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter

            Layout.fillWidth: true

            elide: Text.ElideRight
        }
    }

    // Курсор при наведении

    HoverHandler {
        enabled: control.enabled
        cursorShape: Qt.PointingHandCursor
    }

    // Анимация нажатия

    scale: down ? 0.97 : 1.0

    Behavior on scale {
        NumberAnimation {
            duration: Theme.animationFast
            easing.type: Easing.OutQuad
        }
    }
}