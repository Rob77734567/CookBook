
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import CookBook
import "../components"

Page {
    id: page
    font.family: Theme.fontFamily
    font.pixelSize: 16
    palette.windowText: Theme.textPrimary
    palette.text: Theme.textPrimary
    palette.highlight: Theme.primary

    property int recipeId: -1

    property var recipeData: ({})
    property var ingredients: []
    property var availableIngredientIds: []
    readonly property var missingIngredients: ingredients.filter(function(item) {
        return !page.hasProduct(item.id)
    })
    readonly property int availableCount: ingredients.length - missingIngredients.length

    function hasProduct(id) {
        return availableIngredientIds.indexOf(Number(id)) !== -1
    }

    function refreshIngredients() {
        availableIngredientIds = recipeModel.getUserIngredients().map(function(item) {
            return Number(item.id)
        })
        ingredients = recipeModel.getIngredients(recipeId)
    }
    property var recipeAllergens: []
    property var excludedAllergenIds: []

    function loadAllergens() {
        recipeAllergens = recipeModel.getRecipeAllergens(recipeId)
        let selected = recipeModel.getUserAllergens()
        excludedAllergenIds = selected.map(function(item) { return item.id })
    }

    function isExcluded(allergenId) {
        return excludedAllergenIds.indexOf(allergenId) !== -1
    }

    readonly property bool allergenConflict: recipeAllergens.some(function(item) {
        return page.isExcluded(item.id)
    })

    Connections {
        target: recipeModel
        function onAllergensChanged() { page.loadAllergens() }
        function onFavoritesChanged() { page.favorite = recipeModel.isFavorite(page.recipeId) }
        function onIngredientsChanged() { page.refreshIngredients() }
    }

    property int selectedServings: 1
    property bool favorite: false

    function formatNutrition(value, portions) {
        let amount = Number(value || 0) * portions
        return Number(amount.toFixed(2)).toLocaleString(Qt.locale("ru_RU"), "f", 2)
            .replace(/0+$/, "").replace(/,$/, "")
    }

    background: Rectangle {
        color: Theme.background
    }

    readonly property bool recipeExists: recipeData.id > 0

    function refreshRecipe() {
        let updated = recipeModel.getRecipe(recipeId)
        let previousServings = recipeData.servings
        recipeData = updated
        refreshIngredients()
        if (previousServings !== updated.servings)
            selectedServings = updated.servings || 1
        favorite = recipeModel.isFavorite(recipeId)
        loadAllergens()
    }

    Component.onCompleted: refreshRecipe()
    StackView.onActivated: refreshRecipe()

    Dialog {
        id: deleteDialog
        anchors.centerIn: parent
        width: Math.min(440, page.width - 32)
        modal: true
        title: "Удаление рецепта"
        standardButtons: Dialog.Yes | Dialog.No

        contentItem: Label {
            text: "Удалить рецепт «" + (page.recipeData.title || "")
                  + "»? Это действие нельзя отменить."
            wrapMode: Text.WordWrap
        }

        onAccepted: {
            const oldImagePath = page.recipeData.imagePath || ""
            if (recipeModel.deleteRecipe(page.recipeId)) {
                if (oldImagePath && !imageManager.removeImage(oldImagePath))
                    console.warn("Не удалось удалить фото:", imageManager.lastError())
                if (page.StackView.view)
                    page.StackView.view.pop()
            } else {
                errorLabel.text = recipeModel.lastError() || "Не удалось удалить рецепт."
                errorDialog.open()
            }
        }
    }

    Dialog {
        id: errorDialog
        anchors.centerIn: parent
        width: Math.min(440, page.width - 32)
        modal: true
        title: "Ошибка"
        standardButtons: Dialog.Ok
        contentItem: Label {
            id: errorLabel
            wrapMode: Text.WordWrap
        }
    }

    ScrollView {
        id: recipeScroll
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        anchors.fill: parent
        anchors.margins: Theme.pageMargin
        clip: true

        ColumnLayout {
            width: Math.max(0, recipeScroll.availableWidth)
            spacing: Theme.spacingXl

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingSm
                AppButton {
                    text: "Назад"
                    iconText: "←"
                    variant: "ghost"
                    onClicked: if (page.StackView.view) page.StackView.view.pop()
                }
                Item { Layout.fillWidth: true }
                AppButton {
                    enabled: page.recipeExists
                    text: page.favorite ? "В избранном" : "В избранное"
                    iconText: page.favorite ? "♥" : "♡"
                    variant: page.favorite ? "secondary" : "outline"
                    onClicked: {
                        recipeModel.toggleFavorite(page.recipeId)
                        page.favorite = recipeModel.isFavorite(page.recipeId)
                    }
                }
                AppButton {
                    text: "Редактировать"
                    variant: "secondary"
                    enabled: page.recipeExists
                    onClicked: if (page.StackView.view)
                        page.StackView.view.push(Qt.resolvedUrl("RecipeEditorPage.qml"),
                                                 { recipeId: page.recipeId })
                }
                AppButton {
                    text: "Удалить"
                    variant: "danger"
                    enabled: page.recipeExists
                    onClicked: deleteDialog.open()
                }
            }

            // Изображение блюда
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(360, Math.max(220, width * 0.42))
                radius: Theme.radiusLarge
                color: Theme.surfaceAlt
                clip: true

                Image {
                    id: recipeImage
                    anchors.fill: parent
                    anchors.margins: 8
                    source: page.recipeData.imagePath
                            ? imageManager.imageUrl(page.recipeData.imagePath) : ""
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                    sourceSize.width: 1600
                    sourceSize.height: 1200
                    visible: status === Image.Ready
                }

                Label {
                    anchors.centerIn: parent
                    visible: recipeImage.status !== Image.Ready
                             && recipeImage.status !== Image.Loading
                    text: "🍽"
                    font.pixelSize: 64
                }

                BusyIndicator {
                    anchors.centerIn: parent
                    running: recipeImage.status === Image.Loading
                    visible: running
                }
            }

            // Название
            Label {
                text: recipeData.title || "Рецепт"

                font.pixelSize: Theme.fontHeading
                font.bold: true

                color: Theme.textPrimary

                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }

            // Описание
            Label {
                text: recipeData.description || ""

                font.pixelSize: 16
                color: Theme.textSecondary

                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }

            // Основная информация
            GridLayout {
                Layout.fillWidth: true
                columns: 2

                Label {
                    text: "Время: " +
                          (recipeData.cookingTime || 0) + " мин."
                }

                Label {
                    text: "Сложность: " +
                          (recipeData.difficulty || "Не указана")
                }

                RowLayout {
                    spacing: 8

                    Label {
                        text: "Порций:"
                    }

                    SpinBox {
                        id: servingsSpinBox

                        from: 1
                        to: Math.max(20, page.recipeData.servings || 1)

                        value: page.selectedServings

                        onValueModified: {
                            page.selectedServings = value
                        }
                    }
                }

                Label {
                    text: "На порцию: " +
                          page.formatNutrition(recipeData.calories, 1) + " ккал"
                }
            }

            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: Theme.border
            }

            // Ингредиенты
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: ingredientPanel.implicitHeight + 32
                radius: Theme.radiusLarge
                color: Theme.surface
                border.color: Theme.border
                ColumnLayout {
                    id: ingredientPanel
                    anchors.fill: parent
                    anchors.margins: Theme.spacingLg
                    spacing: Theme.spacingMd
                    Label {
                        text: "Ингредиенты"

                        font.pixelSize: Theme.fontTitle
                        font.bold: true
                        color: Theme.textPrimary
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "В наличии: " + page.availableCount + " из " + page.ingredients.length
                            color: Theme.success
                            font.pixelSize: 16
                            Layout.fillWidth: true
                        }
                        Label {
                            text: "Не хватает: " + page.missingIngredients.length
                            color: page.missingIngredients.length ? Theme.warning : Theme.success
                            font.pixelSize: 16
                        }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 8
                        radius: 4
                        color: Theme.surfaceAlt
                        Rectangle {
                            height: parent.height
                            width: page.ingredients.length ? parent.width * page.availableCount / page.ingredients.length : 0
                            radius: 4
                            color: Theme.success
                        }
                    }
                    Repeater {
                        model: page.ingredients

                        delegate: RowLayout {
                            required property var modelData

                            Layout.fillWidth: true

                            Label {
                                text: page.hasProduct(modelData.id) ? "✓" : "!"
                                color: page.hasProduct(modelData.id) ? Theme.success : Theme.warning
                                font.pixelSize: 16
                                font.bold: true
                                Layout.preferredWidth: 20
                            }
                            Label {
                                text: modelData.name
                                wrapMode: Text.WordWrap

                                color: Theme.textPrimary
                                font.pixelSize: 16

                                Layout.fillWidth: true
                            }

                            Label {
                                text: Number(
                                    (
                                        modelData.amount *
                                        page.selectedServings /
                                        (page.recipeData.servings || 1)
                                    ).toFixed(2)
                                ) + " " + modelData.unit

                                color: Theme.textSecondary
                                font.pixelSize: 16
                            }
                        }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        visible: page.ingredients.length > 0
                        implicitHeight: missingPanel.implicitHeight + 24
                        radius: Theme.radiusMedium
                        color: page.missingIngredients.length ? Theme.warningLight : Theme.successLight
                        ColumnLayout {
                            id: missingPanel
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 6
                            Label {
                                Layout.fillWidth: true
                                text: page.missingIngredients.length ? "Недостающие продукты" : "Все продукты отмечены в наличии"
                                font.bold: true
                                font.pixelSize: 16
                                color: Theme.textPrimary
                                wrapMode: Text.WordWrap
                            }
                            Label {
                                Layout.fillWidth: true
                                visible: page.missingIngredients.length > 0
                                text: page.missingIngredients.map(function(item) { return item.name }).join(", ")
                                wrapMode: Text.WordWrap
                                font.pixelSize: 16
                                color: Theme.textPrimary
                            }
                            Label {
                                Layout.fillWidth: true
                                text: "Учитывается наличие продуктов в разделе «Мои продукты», без проверки их количества."
                                wrapMode: Text.WordWrap
                                font.pixelSize: 14
                                color: Theme.textSecondary
                            }
                        }
                    }
                }
            }


            // Инструкция
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: instructionPanel.implicitHeight + 32
                radius: Theme.radiusLarge
                color: Theme.surface
                border.color: Theme.border
                ColumnLayout {
                    id: instructionPanel
                    anchors.fill: parent
                    anchors.margins: Theme.spacingLg
                    spacing: Theme.spacingMd
                    Label {
                        text: "Приготовление"

                        font.pixelSize: Theme.fontTitle
                        font.bold: true
                        color: Theme.textPrimary
                    }

                    Label {
                        text: recipeData.instructions || ""

                        font.pixelSize: 16
                        color: Theme.textPrimary

                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }

                }
            }

            // Пищевая ценность: исходные данные на одну порцию
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: nutritionContent.implicitHeight + 32
                radius: Theme.radiusLarge
                color: Theme.surface
                border.color: Theme.border

                ColumnLayout {
                    id: nutritionContent
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12

                    Label {
                        text: "Пищевая ценность"
                        font.pixelSize: Theme.fontTitle
                        font.bold: true
                        color: Theme.textPrimary
                    }

                    Label {
                        Layout.fillWidth: true
                        text: "Выбрано порций: " + page.selectedServings
                        color: Theme.textSecondary
                        wrapMode: Text.WordWrap
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 3
                        columnSpacing: 12
                        rowSpacing: 12

                        Label { text: "Показатель"; font.bold: true; Layout.fillWidth: true }
                        Label { text: "На порцию"; font.bold: true; Layout.fillWidth: true }
                        Label { text: "Всего"; font.bold: true; Layout.fillWidth: true }

                        Label { text: "Калории"; color: Theme.textPrimary }
                        Label { text: page.formatNutrition(page.recipeData.calories, 1) + " ккал"; color: Theme.textSecondary }
                        Label { text: page.formatNutrition(page.recipeData.calories, page.selectedServings) + " ккал"; font.bold: true; color: Theme.textPrimary }

                        Label { text: "Белки"; color: Theme.textPrimary }
                        Label { text: page.formatNutrition(page.recipeData.proteins, 1) + " г"; color: Theme.textSecondary }
                        Label { text: page.formatNutrition(page.recipeData.proteins, page.selectedServings) + " г"; font.bold: true; color: Theme.textPrimary }

                        Label { text: "Жиры"; color: Theme.textPrimary }
                        Label { text: page.formatNutrition(page.recipeData.fats, 1) + " г"; color: Theme.textSecondary }
                        Label { text: page.formatNutrition(page.recipeData.fats, page.selectedServings) + " г"; font.bold: true; color: Theme.textPrimary }

                        Label { text: "Углеводы"; color: Theme.textPrimary }
                        Label { text: page.formatNutrition(page.recipeData.carbohydrates, 1) + " г"; color: Theme.textSecondary }
                        Label { text: page.formatNutrition(page.recipeData.carbohydrates, page.selectedServings) + " г"; font.bold: true; color: Theme.textPrimary }

                    }

                    Label {
                        Layout.fillWidth: true
                        text: "Значения указаны автором рецепта и пересчитываются пропорционально количеству порций."
                        color: Theme.textSecondary
                        font.pixelSize: 14
                        wrapMode: Text.WordWrap
                    }
                }
            }


            // Аллергены
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: allergenContent.implicitHeight + 32
                radius: Theme.radiusLarge
                color: Theme.surface
                border.color: Theme.border

                ColumnLayout {
                    id: allergenContent
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12

                    Label {
                        text: "Аллергены"
                        font.pixelSize: Theme.fontTitle
                        font.bold: true
                        color: Theme.textPrimary
                    }

                    Flow {
                        Layout.fillWidth: true
                        Layout.preferredHeight: childrenRect.height
                        spacing: 8
                        visible: page.recipeAllergens.length > 0

                        Repeater {
                            model: page.recipeAllergens
                            delegate: Rectangle {
                                required property var modelData
                                property bool excluded: page.isExcluded(modelData.id)
                                width: Math.min(allergenLabel.implicitWidth + 24, allergenContent.width)
                                height: allergenLabel.implicitHeight + 16
                                radius: Theme.radiusMedium
                                color: excluded ? Theme.dangerLight : Theme.warningLight
                                Label {
                                    id: allergenLabel
                                    anchors.fill: parent
                                    anchors.margins: 8
                                    text: modelData.name
                                    color: excluded ? Theme.danger : Theme.warning
                                    wrapMode: Text.Wrap
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: page.recipeAllergens.length === 0
                        text: "В базе нет зарегистрированных аллергенов для этого рецепта."
                        color: Theme.textSecondary
                        wrapMode: Text.WordWrap
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        visible: page.allergenConflict
                        implicitHeight: conflictLabel.implicitHeight + 24
                        radius: Theme.radiusMedium
                        color: Theme.dangerLight
                        Label {
                            id: conflictLabel
                            anchors.fill: parent
                            anchors.margins: 12
                            text: "Внимание: рецепт содержит аллергены, которые вы выбрали для исключения."
                            color: Theme.danger
                            font.bold: true
                            wrapMode: Text.WordWrap
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        text: "Информация основана на данных о составе в приложении и не гарантирует безопасность блюда. Проверяйте состав продуктов."
                        color: Theme.textSecondary
                        font.pixelSize: 14
                        wrapMode: Text.WordWrap
                    }
                }
            }

            Item {
                Layout.preferredHeight: 25
            }
        }
    }
}
