import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import CookBook

Rectangle {
    id: card

    // Данные рецепта

    required property int recipeId
    required property string title

    property string description: ""
    property string imagePath: ""
    property string difficulty: ""

    property int cookingTime: 0
    property int servings: 1
    property real calories: 0

    property bool favorite: false

    // Сигналы

    signal openRequested(int id)
    signal favoriteRequested(int id)

    // Размеры карточки

    implicitWidth: Theme.cardWidth
    implicitHeight: 360

    radius: Theme.radiusLarge

    color: Theme.surface

    border.width: 1
    border.color: cardHover.hovered
                  ? Theme.primary
                  : Theme.border

    clip: true

    Behavior on border.color {
        ColorAnimation {
            duration: Theme.animationFast
        }
    }

    HoverHandler {
        id: cardHover
    }

    ColumnLayout {
        anchors.fill: parent

        spacing: 0

        // ====================================
        // ФОТОГРАФИЯ
        // ====================================

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.cardImageHeight

            color: Theme.surfaceAlt

            clip: true

            Image {
                id: recipeImage

                anchors.fill: parent

                source: card.imagePath.length > 0
                        ? imageManager.imageUrl(card.imagePath)
                        : ""

                fillMode: Image.PreserveAspectCrop

                asynchronous: true

                sourceSize.width: 640
                sourceSize.height: 480

                visible: status === Image.Ready
            }

            // Заглушка фотографии

            Column {
                anchors.centerIn: parent

                spacing: Theme.spacingSm

                visible: recipeImage.status !== Image.Ready
                         && recipeImage.status !== Image.Loading

                Label {
                    anchors.horizontalCenter: parent.horizontalCenter

                    text: "🍽"

                    font.pixelSize: 44
                }

                Label {
                    anchors.horizontalCenter: parent.horizontalCenter

                    text: "Нет фотографии"

                    font.family: Theme.fontFamily
                    font.pixelSize: 14

                    color: Theme.textSecondary
                }
            }

            // Индикатор загрузки

            BusyIndicator {
                anchors.centerIn: parent

                running: recipeImage.status === Image.Loading
                visible: running

                width: 36
                height: 36
            }

            // Открытие рецепта по фотографии

            TapHandler {
                onTapped: {
                    card.openRequested(card.recipeId)
                }
            }

            // Кнопка избранного

            Rectangle {
                id: favoriteBackground

                anchors.top: parent.top
                anchors.right: parent.right

                anchors.margins: Theme.spacingMd

                width: 38
                height: 38

                radius: 19

                color: favoriteButton.hovered
                       ? Theme.dangerLight
                       : Theme.surface

                border.width: 1
                border.color: Theme.border

                Behavior on color {
                    ColorAnimation {
                        duration: Theme.animationFast
                    }
                }

                Button {
                    id: favoriteButton

                    anchors.fill: parent

                    hoverEnabled: true

                    background: Item {}

                    contentItem: Label {
                        text: card.favorite ? "♥" : "♡"

                        font.pixelSize: 25

                        color: card.favorite
                               ? Theme.danger
                               : Theme.textSecondary

                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }

                    Accessible.name: card.favorite
                                     ? "Удалить из избранного"
                                     : "Добавить в избранное"

                    ToolTip.visible: hovered

                    ToolTip.text: card.favorite
                                  ? "Удалить из избранного"
                                  : "Добавить в избранное"

                    onClicked: {
                        card.favoriteRequested(card.recipeId)
                    }

                    HoverHandler {
                        cursorShape: Qt.PointingHandCursor
                    }
                }
            }
        }

        // ====================================
        // ИНФОРМАЦИЯ О РЕЦЕПТЕ
        // ====================================

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Layout.margins: Theme.spacingMd

            spacing: 5

            // Название

            Label {
                Layout.fillWidth: true

                text: card.title

                font.family: Theme.fontFamily
                font.pixelSize: 20
                font.bold: true

                color: Theme.textPrimary

                elide: Text.ElideRight
            }

            // Описание

            Label {
                Layout.fillWidth: true
                Layout.preferredHeight: 38

                text: card.description.length > 0
                      ? card.description
                      : "Описание отсутствует"

                font.family: Theme.fontFamily
                font.pixelSize: 14

                color: Theme.textSecondary

                wrapMode: Text.WordWrap
                maximumLineCount: 2

                elide: Text.ElideRight
            }

            // Время и калорийность

            RowLayout {
                Layout.fillWidth: true

                spacing: Theme.spacingSm

                Label {
                    text: "◷ " + card.cookingTime + " мин"

                    font.family: Theme.fontFamily
                    font.pixelSize: 14

                    color: Theme.textSecondary
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: Number(card.calories)
                          .toLocaleString(Qt.locale("ru_RU"), "f", 0)
                          + " ккал"

                    font.family: Theme.fontFamily
                    font.pixelSize: 14

                    color: Theme.textSecondary

                    ToolTip.visible: calorieHover.hovered
                    ToolTip.text: "Калорийность одной порции"

                    HoverHandler {
                        id: calorieHover
                    }
                }
            }

            // Сложность и порции

            RowLayout {
                Layout.fillWidth: true

                spacing: Theme.spacingSm

                Rectangle {
                    visible: card.difficulty.length > 0

                    implicitWidth: difficultyLabel.implicitWidth + 18
                    implicitHeight: 26

                    radius: Theme.radiusSmall

                    color: Theme.difficultyBackground(
                               card.difficulty
                           )

                    Label {
                        id: difficultyLabel

                        anchors.centerIn: parent

                        text: card.difficulty

                        font.family: Theme.fontFamily
                        font.pixelSize: 14
                        font.weight: Font.DemiBold

                        color: Theme.difficultyColor(
                                   card.difficulty
                               )
                    }
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Порций: " + card.servings

                    font.family: Theme.fontFamily
                    font.pixelSize: 14

                    color: Theme.textSecondary
                }
            }

            Item {
                Layout.fillHeight: true
            }

            // Кнопка открытия

            AppButton {
                Layout.fillWidth: true

                text: "Открыть рецепт →"

                variant: "primary"

                onClicked: {
                    card.openRequested(card.recipeId)
                }
            }
        }
    }
}