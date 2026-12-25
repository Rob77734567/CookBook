import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import CookBook

Dialog {
    id: dialog

    title: editing ? "Редактирование ингредиента" : "Добавление ингредиента"
    modal: true
    anchors.centerIn: parent
    width: Math.min(520, parent ? parent.width - 32 : 520)
    height: Math.min(640, parent ? parent.height - 32 : 640)
    standardButtons: Dialog.NoButton
    padding: Theme.spacingXl
    font.family: Theme.fontFamily
    palette.window: Theme.surface
    palette.base: Theme.surface
    palette.text: Theme.textPrimary
    palette.windowText: Theme.textPrimary
    palette.highlight: Theme.primary
    palette.highlightedText: Theme.textOnPrimary
    background: Rectangle {
        color: Theme.surface
        radius: Theme.radiusLarge
        border.color: Theme.border
    }

    property int ingredientId: -1
    readonly property bool editing: ingredientId > 0
    property bool formReady: false
    property bool addToUserProductsByDefault: false
    property var selectedAllergenIds: []
    property var availableAllergens: []
    property string errorMessage: ""

    signal ingredientCreated(int ingredientId)
    signal ingredientUpdated(int ingredientId)

    function openForCreate() {
        ingredientId = -1
        open()
    }

    function openForEdit(id) {
        ingredientId = id
        open()
    }

    function resetForm() {
        formReady = false
        nameField.text = ""
        categoryBox.model = recipeModel.getIngredientCategories()
        categoryBox.currentIndex = -1
        categoryBox.editText = ""
        availableAllergens = recipeModel.getAllAllergens()
        selectedAllergenIds = []
        pantryCheck.checked = addToUserProductsByDefault
        errorMessage = ""

        if (editing) {
            let data = recipeModel.getIngredient(ingredientId)
            if (!data || !(data.id > 0)) {
                errorMessage = "Не удалось загрузить ингредиент."
                return
            }
            nameField.text = data.name || ""
            categoryBox.editText = data.category || ""
            let allergens = recipeModel.getIngredientAllergens(ingredientId)
            selectedAllergenIds = allergens.map(function(item) { return item.id })
        }
        formReady = true
    }

    function setAllergen(id, checked) {
        let ids = selectedAllergenIds.slice()
        let index = ids.indexOf(id)
        if (checked && index === -1)
            ids.push(id)
        else if (!checked && index !== -1)
            ids.splice(index, 1)
        selectedAllergenIds = ids
    }

    function saveIngredient() {
        if (!formReady)
            return
        errorMessage = ""
        if (nameField.text.trim().length === 0) {
            errorMessage = "Введите название ингредиента."
            nameField.forceActiveFocus()
            return
        }

        if (editing) {
            let id = ingredientId
            if (!recipeModel.updateIngredient(
                    id, nameField.text.trim(), categoryBox.editText.trim(),
                    selectedAllergenIds)) {
                errorMessage = recipeModel.lastError() || "Не удалось обновить ингредиент."
                return
            }
            dialog.accept()
            dialog.ingredientUpdated(id)
            return
        }

        let newId = recipeModel.createIngredient(
            nameField.text.trim(),
            categoryBox.editText.trim(),
            selectedAllergenIds,
            pantryCheck.checked
        )

        if (newId <= 0) {
            errorMessage = recipeModel.lastError()
            if (!errorMessage)
                errorMessage = "Не удалось сохранить ингредиент."
            return
        }

        dialog.accept()
        dialog.ingredientCreated(newId)
    }

    onAboutToShow: resetForm()
    onOpened: nameField.forceActiveFocus()
    onClosed: ingredientId = -1

    contentItem: ScrollView {
        id: scroll
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

        ColumnLayout {
            width: scroll.availableWidth
            spacing: Theme.spacingMd

            Label {
                text: "Название ингредиента"
                font.bold: true
                font.pixelSize: Theme.fontMedium
                color: Theme.textPrimary
            }
            TextField {
                id: nameField
                Layout.fillWidth: true
                placeholderText: "Например, арахисовая паста"
                selectByMouse: true
                Layout.preferredHeight: Theme.inputHeight
                background: Rectangle {
                    radius: Theme.radiusMedium
                    color: Theme.surface
                    border.color: nameField.activeFocus ? Theme.primary : Theme.border
                }
                onTextEdited: dialog.errorMessage = ""
            }
            Label {
                text: "Категория"
                font.bold: true
                font.pixelSize: Theme.fontMedium
                color: Theme.textPrimary
            }
            ComboBox {
                id: categoryBox
                Layout.fillWidth: true
                editable: true
                Layout.preferredHeight: Theme.inputHeight
                model: []
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: "Выберите категорию или введите новую. Если оставить поле пустым, будет использовано «Прочее»."
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSmall
            }
            Label {
                text: "Аллергены (" + dialog.selectedAllergenIds.length + ")"
                font.bold: true
                font.pixelSize: Theme.fontMedium
                color: Theme.textPrimary
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: "Отметьте известные аллергены по составу продукта. Отсутствие отметок не гарантирует безопасность."
                color: Theme.warning
                font.pixelSize: Theme.fontSmall
            }
            Repeater {
                model: dialog.availableAllergens
                delegate: CheckBox {
                    font.pixelSize: Theme.fontBody
                    required property var modelData
                    Layout.fillWidth: true
                    text: modelData.name
                    checked: dialog.selectedAllergenIds.indexOf(modelData.id) !== -1
                    onToggled: dialog.setAllergen(modelData.id, checked)
                }
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                visible: !dialog.editing
                color: Theme.border
            }
            CheckBox {
                id: pantryCheck
                visible: !dialog.editing
                Layout.fillWidth: true
                text: "Добавить в мои продукты"
            }
            Label {
                Layout.fillWidth: true
                visible: dialog.errorMessage.length > 0
                text: dialog.errorMessage
                color: Theme.danger
                wrapMode: Text.WordWrap
            }
        }
    }

    footer: DialogButtonBox {
        AppButton {
            variant: "outline"
            text: "Отмена"
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
        AppButton {
            variant: "primary"
            text: "Сохранить"
            highlighted: true
            enabled: dialog.formReady
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: dialog.saveIngredient()
        }
        onRejected: dialog.reject()
    }
}
