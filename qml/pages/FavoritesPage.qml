import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import CookBook
import "../components"

Page {
    id: page

    property var favoriteRecipes: []

    function refreshFavorites() {
        favoriteRecipes = recipeModel.getFavorites()
    }

    Component.onCompleted: refreshFavorites()

    StackView.onActivated: refreshFavorites()

    Connections {
        target: recipeModel

        function onFavoritesChanged() {
            page.refreshFavorites()
        }

        function onRecipesChanged() {
            page.refreshFavorites()
        }
    }

    background: Rectangle {
        color: Theme.background
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.pageMargin

        spacing: Theme.spacingXl

        // ====================================
        // ЗАГОЛОВОК
        // ====================================

        RowLayout {
            Layout.fillWidth: true

            ColumnLayout {
                Layout.fillWidth: true

                spacing: Theme.spacingXs

                Label {
                    text: "Избранное"

                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontHeading
                    font.bold: true

                    color: Theme.textPrimary
                }

                Label {
                    text: "Коллекция ваших любимых рецептов"

                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontBody

                    color: Theme.textSecondary
                }
            }

            Rectangle {
                implicitWidth: countLabel.implicitWidth + 28
                implicitHeight: 36

                radius: Theme.radiusMedium

                color: Theme.primaryLight

                Label {
                    id: countLabel

                    anchors.centerIn: parent

                    text: "♥  " + page.favoriteRecipes.length

                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontMedium
                    font.bold: true

                    color: Theme.primary
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1

            color: Theme.border
        }

        // ====================================
        // КАТАЛОГ ИЗБРАННОГО
        // ====================================

        GridView {
            id: favoritesGrid

            Layout.fillWidth: true
            Layout.fillHeight: true

            visible: page.favoriteRecipes.length > 0

            clip: true

            model: page.favoriteRecipes

            cellWidth: width / Math.max(
                1,
                Math.floor(
                    width / (
                        Theme.cardWidth + Theme.spacingMd
                    )
                )
            )

            cellHeight: 360 + Theme.spacingMd

            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
            }

            delegate: Item {
                id: favoriteDelegate

                required property var modelData

                property var details:
                    recipeModel.getRecipe(modelData.id)

                width: favoritesGrid.cellWidth
                height: favoritesGrid.cellHeight

                RecipeCard {
                    anchors.fill: parent

                    anchors.rightMargin: Theme.spacingMd
                    anchors.bottomMargin: Theme.spacingMd

                    recipeId: favoriteDelegate.modelData.id

                    title: favoriteDelegate.modelData.title || ""

                    description:
                        favoriteDelegate.details.description || ""

                    imagePath:
                        favoriteDelegate.modelData.imagePath || ""

                    cookingTime:
                        favoriteDelegate.modelData.cookingTime || 0

                    difficulty:
                        favoriteDelegate.details.difficulty || ""

                    servings:
                        favoriteDelegate.details.servings || 1

                    calories:
                        favoriteDelegate.modelData.calories || 0

                    favorite: true

                    onOpenRequested: function(id) {
                        if (page.StackView.view) {
                            page.StackView.view.push(
                                Qt.resolvedUrl("RecipePage.qml"),
                                { recipeId: id }
                            )
                        }
                    }

                    onFavoriteRequested: function(id) {
                        recipeModel.toggleFavorite(id)
                    }
                }
            }
        }

        // ====================================
        // ПУСТОЕ ИЗБРАННОЕ
        // ====================================

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            visible: page.favoriteRecipes.length === 0

            ColumnLayout {
                anchors.centerIn: parent

                width: Math.min(parent.width, 420)

                spacing: Theme.spacingLg

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter

                    implicitWidth: 100
                    implicitHeight: 100

                    radius: 50

                    color: Theme.primaryLight

                    Label {
                        anchors.centerIn: parent

                        text: "♡"

                        font.pixelSize: 56

                        color: Theme.primary
                    }
                }

                Label {
                    Layout.fillWidth: true

                    text: "Здесь пока пусто"

                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontTitle
                    font.bold: true

                    color: Theme.textPrimary

                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }

                Label {
                    Layout.fillWidth: true

                    text: "Добавляйте понравившиеся рецепты "
                          + "в избранное, чтобы всегда иметь "
                          + "их под рукой."

                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontBody

                    color: Theme.textSecondary

                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }

                AppButton {
                    Layout.alignment: Qt.AlignHCenter

                    text: "Перейти в каталог"

                    iconText: "←"
                    variant: "primary"

                    onClicked: {
                        if (page.StackView.view)
                            page.StackView.view.pop()
                    }
                }
            }
        }
    }
}