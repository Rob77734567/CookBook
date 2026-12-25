import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs as Dialogs
import CookBook
import "../components"

Page {
    id: page
    objectName: "recipeEditor"
    property var units: ["г", "мл", "ч. л.", "ст. л.", "шт."]
    property int selectedIngredientId: -1
    font.family: Theme.fontFamily
    palette.text: Theme.textPrimary
    palette.windowText: Theme.textPrimary
    palette.base: Theme.surface
    palette.highlight: Theme.primary
    property int recipeId: -1
    readonly property bool editing: recipeId > 0
    property var categories: []
    property var availableIngredients: []
    property string errorMessage: ""
    property bool ready: false
    property string imagePath: ""
    property string originalImagePath: ""
    property string pendingImagePath: ""

    function discardPendingImage() {
        if (pendingImagePath !== "") {
            if (!imageManager.removeImage(pendingImagePath))
                console.warn(imageManager.lastError())
            pendingImagePath = ""
        }
    }

    function chooseImage(url) {
        let path = imageManager.importImage(url)
        if (!path) {
            errorMessage = imageManager.lastError() || "Не удалось загрузить фото."
            return
        }
        discardPendingImage()
        pendingImagePath = path
        imagePath = path
        errorMessage = ""
    }

    function clearImage() {
        discardPendingImage()
        imagePath = ""
    }

    function cancelEditing() {
        discardPendingImage()
        imagePath = originalImagePath
        if (page.StackView.view) page.StackView.view.pop()
    }

    ListModel { id: composition }

    function indexById(items, id) {
        for (let i = 0; i < items.length; ++i)
            if (items[i].id === id) return i
        return -1
    }

    function refreshIngredients(selectedId) {
        availableIngredients = recipeModel.getAllIngredients()
        selectedIngredientId = selectedId
    }

    function loadForm() {
        categories = recipeModel.getAllCategories()
        categoryBox.currentIndex = categories.length ? 0 : -1
        refreshIngredients(-1)
        if (editing) {
            let data = recipeModel.getRecipe(recipeId)
            if (!data || data.id === undefined) {
                errorMessage = "Рецепт не найден."
                return
            }
            titleField.text = data.title
            descriptionField.text = data.description
            categoryBox.currentIndex = indexById(categories, data.categoryId)
            timeField.value = data.cookingTime
            servingsField.value = data.servings
            let difficulty = data.difficulty
            if (difficulty === "Легкая") difficulty = "Легко"
            if (difficulty === "Средняя") difficulty = "Средне"
            if (difficulty === "Сложная") difficulty = "Сложно"
            difficultyBox.currentIndex = difficultyBox.find(difficulty)
            instructionsField.text = data.instructions
            imagePath = data.imagePath || ""
            originalImagePath = imagePath
            caloriesField.text = String(data.calories)
            proteinsField.text = String(data.proteins)
            fatsField.text = String(data.fats)
            carbsField.text = String(data.carbohydrates)
            let items = recipeModel.getIngredients(recipeId)
            for (let i = 0; i < items.length; ++i)
                composition.append({ingredientId: items[i].id, ingredientName: items[i].name,
                                    quantity: items[i].amount, unitName: items[i].unit})
        }
        ready = true
    }

    function numberFrom(text) {
        let value = text.trim().replace(",", ".")
        return value.length ? Number(value) : NaN
    }

    function addIngredient() {
        errorMessage = ""
        let selectedIndex = indexById(availableIngredients, selectedIngredientId)
        if (selectedIndex < 0) {
            errorMessage = "Выберите ингредиент."
            return
        }
        let item = availableIngredients[selectedIndex]
        let amount = numberFrom(amountField.text)
        let unit = unitField.currentText
        if (!isFinite(amount) || amount <= 0 || !unit) {
            errorMessage = "Укажите положительное количество и единицу измерения."
            return
        }
        for (let i = 0; i < composition.count; ++i) {
            if (composition.get(i).ingredientId === item.id) {
                errorMessage = "Этот ингредиент уже добавлен. Измените его количество в списке."
                return
            }
        }
        composition.append({ingredientId: item.id, ingredientName: item.name,
                            quantity: amount, unitName: unit})
        amountField.text = ""
        selectedIngredientId = -1
    }

    function saveRecipe() {
        errorMessage = ""
        if (!ready) return
        if (categoryBox.currentIndex < 0 || difficultyBox.currentIndex < 0) {
            errorMessage = "Выберите категорию и сложность."
            return
        }
        let nutrition = [caloriesField, proteinsField, fatsField, carbsField].map(
                    function(field) { return numberFrom(field.text) })
        if (nutrition.some(function(n) { return !isFinite(n) || n < 0 })) {
            errorMessage = "КБЖУ должны быть неотрицательными числами."
            return
        }
        let data = {title: titleField.text.trim(), description: descriptionField.text.trim(),
                    categoryId: categories[categoryBox.currentIndex].id,
                    cookingTime: timeField.value, servings: servingsField.value,
                    difficulty: difficultyBox.currentText, instructions: instructionsField.text.trim(),
                    imagePath: imagePath, calories: nutrition[0], proteins: nutrition[1],
                    fats: nutrition[2], carbohydrates: nutrition[3]}
        let items = []
        for (let i = 0; i < composition.count; ++i) {
            let item = composition.get(i)
            items.push({id: item.ingredientId, amount: item.quantity, unit: item.unitName})
        }
        let success = editing ? recipeModel.updateRecipe(recipeId, data, items)
                              : recipeModel.createRecipe(data, items) > 0
        if (!success) {
            errorMessage = recipeModel.lastError() || "Не удалось сохранить рецепт."
            return
        }
        // База уже ссылается на новую фотографию: больше не считаем её временной.
        pendingImagePath = ""
        if (originalImagePath && originalImagePath !== imagePath) {
            if (!imageManager.removeImage(originalImagePath))
                console.warn(imageManager.lastError())
        }
        originalImagePath = imagePath
        if (page.StackView.view) page.StackView.view.pop()
    }

    StackView.onRemoved: discardPendingImage()

    Dialogs.FileDialog {
        id: photoDialog
        title: "Выберите фотографию блюда"
        fileMode: Dialogs.FileDialog.OpenFile
        nameFilters: ["Изображения (*.jpg *.jpeg *.png *.webp)"]
        onAccepted: page.chooseImage(selectedFile)
    }

    Component.onCompleted: loadForm()

    IngredientDialog {
        id: ingredientDialog
        addToUserProductsByDefault: false
        onIngredientCreated: function(ingredientId) { page.refreshIngredients(ingredientId) }
    }

    Dialog {
        id: ingredientPicker
        title: "Выберите ингредиент"
        modal: true
        anchors.centerIn: parent
        width: Math.min(520, page.width - 32)
        height: Math.min(520, page.height - 32)
        standardButtons: Dialog.Cancel
        onOpened: { ingredientSearch.text = ""; ingredientSearch.forceActiveFocus() }
        contentItem: ColumnLayout {
            TextField {
                id: ingredientSearch
                Layout.fillWidth: true
                placeholderText: "Поиск ингредиентов..."
            }
            ListView {
                id: ingredientResults
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: page.availableIngredients.filter(function(item) {
                    return item.name.toLowerCase().indexOf(ingredientSearch.text.trim().toLowerCase()) >= 0
                })
                delegate: ItemDelegate {
                    required property var modelData
                    width: ingredientResults.width
                    text: modelData.name
                    onClicked: { page.selectedIngredientId = modelData.id; ingredientPicker.accept() }
                }
                ScrollBar.vertical: ScrollBar {}
            }
            Label { visible: ingredientResults.count === 0; text: "Ничего не найдено" }
        }
    }

    background: Rectangle { color: Theme.background }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.pageMargin
        spacing: Theme.spacingMd
        RowLayout {
            Layout.fillWidth: true
            Label { text: page.editing ? "Редактирование рецепта" : "Новый рецепт"; font.pixelSize: Theme.fontHeading; color: Theme.textPrimary; font.bold: true; Layout.fillWidth: true; wrapMode: Text.Wrap }
        }
        ScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical.policy: ScrollBar.AsNeeded
            ColumnLayout {
                width: scroll.availableWidth
                spacing: Theme.spacingLg
                Frame {
                    Layout.fillWidth: true
                    padding: Theme.spacingLg
                    background: Rectangle { color: Theme.surface; radius: Theme.radiusLarge; border.color: Theme.border }
                    contentItem: ColumnLayout {
                        spacing: Theme.spacingMd
                        Label { text: "Фотография блюда"; font.pixelSize: Theme.fontSubtitle; color: Theme.textPrimary; font.bold: true }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 260
                            radius: Theme.radiusMedium
                            color: Theme.surfaceAlt
                            clip: true
                            Image {
                                id: photoPreview
                                anchors.fill: parent
                                anchors.margins: 4
                                source: page.imagePath ? imageManager.imageUrl(page.imagePath) : ""
                                fillMode: Image.PreserveAspectFit
                                asynchronous: true
                                sourceSize.width: 1200
                                sourceSize.height: 1200
                            }
                            Label {
                                anchors.centerIn: parent
                                visible: photoPreview.status !== Image.Ready
                                text: photoPreview.status === Image.Loading ? "Загрузка…" :
                                      page.imagePath ? "Фото недоступно" : "Фото не выбрано"
                                color: Theme.textSecondary
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            AppButton {
                                text: page.imagePath ? "Заменить фото" : "Выбрать фото"
                                enabled: page.ready
                                onClicked: photoDialog.open()
                            }
                            AppButton {
                                variant: "outline"
                                text: "Удалить фото"
                                enabled: page.ready && page.imagePath !== ""
                                onClicked: page.clearImage()
                            }
                            Item { Layout.fillWidth: true }
                        }
                        Label { text: "JPEG, PNG, WebP — до 25 МБ"; color: Theme.textSecondary }
                    }
                }

                Frame {
                    Layout.fillWidth: true
                    padding: Theme.spacingLg
                    background: Rectangle { color: Theme.surface; radius: Theme.radiusLarge; border.color: Theme.border }
                    contentItem: ColumnLayout {
                        spacing: Theme.spacingMd
                        Label { text: "Основная информация"; font.pixelSize: Theme.fontSubtitle; color: Theme.textPrimary; font.bold: true }
                        Label { text: "Название" }
                        TextField { id: titleField; Layout.fillWidth: true; placeholderText: "Название блюда" }
                        Label { text: "Описание" }
                        TextArea { id: descriptionField; Layout.fillWidth: true; Layout.preferredHeight: 85; wrapMode: TextEdit.Wrap; placeholderText: "Краткое описание"; padding: 10; background: Rectangle { color: Theme.surface; radius: Theme.radiusMedium; border.width: 1; border.color: descriptionField.activeFocus ? Theme.primary : Theme.border } }
                        Label { text: "Категория" }
                        ComboBox { id: categoryBox; Layout.fillWidth: true; model: page.categories; textRole: "name" }
                        Label { text: "Сложность" }
                        ComboBox { id: difficultyBox; Layout.fillWidth: true; model: ["Легко", "Средне", "Сложно"] }
                        RowLayout {
                            Layout.fillWidth: true
                            Label { text: "Время (мин)" }
                            SpinBox { id: timeField; from: 1; to: 99999; value: 30; editable: true }
                            Label { text: "Порции" }
                            SpinBox { id: servingsField; from: 1; to: 9999; value: 2; editable: true }
                        }
                    }
                }

                Frame {
                    Layout.fillWidth: true
                    padding: Theme.spacingLg
                    background: Rectangle { color: Theme.surface; radius: Theme.radiusLarge; border.color: Theme.border }
                    contentItem: ColumnLayout {
                        spacing: Theme.spacingMd
                        Label { text: "Ингредиенты на указанное количество порций"; font.pixelSize: Theme.fontSubtitle; color: Theme.textPrimary; font.bold: true; Layout.fillWidth: true; wrapMode: Text.Wrap }
                        RowLayout {
                            Layout.fillWidth: true
                            AppButton {
                                Layout.fillWidth: true
                                variant: "outline"
                                text: {
                                    let i = page.indexById(page.availableIngredients, page.selectedIngredientId)
                                    return i < 0 ? "Выберите ингредиент" : page.availableIngredients[i].name
                                }
                                onClicked: ingredientPicker.open()
                            }
                            AppButton { text: "Новый ингредиент"; onClicked: ingredientDialog.openForCreate() }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            TextField { id: amountField; Layout.fillWidth: true; placeholderText: "Количество"; inputMethodHints: Qt.ImhFormattedNumbersOnly }
                            ComboBox { id: unitField; Layout.fillWidth: true; model: page.units }
                            AppButton { text: "Добавить"; onClicked: page.addIngredient() }
                        }
                        Label { visible: composition.count === 0; text: "Ингредиенты пока не добавлены."; color: Theme.textSecondary }
                        Repeater {
                            model: composition
                            delegate: RowLayout {
                                required property int index
                                required property string ingredientName
                                required property real quantity
                                required property string unitName
                                Layout.fillWidth: true
                                Label { text: ingredientName; Layout.fillWidth: true; wrapMode: Text.Wrap }
                                TextField {
                                    Layout.preferredWidth: 100
                                    text: String(quantity)
                                    onEditingFinished: {
                                        let n = page.numberFrom(text)
                                        if (isFinite(n) && n > 0) composition.setProperty(index, "quantity", n)
                                        else text = String(quantity)
                                    }
                                }
                                ComboBox {
                                    Layout.preferredWidth: 110
                                    model: page.units.indexOf(unitName) >= 0 ? page.units : page.units.concat([unitName])
                                    currentIndex: model.indexOf(unitName)
                                    onActivated: composition.setProperty(index, "unitName", currentText)
                                }
                                AppButton { variant: "danger"; compact: true; text: "Удалить"; onClicked: composition.remove(index) }
                            }
                        }
                    }
                }

                Frame {
                    Layout.fillWidth: true
                    padding: Theme.spacingLg
                    background: Rectangle { color: Theme.surface; radius: Theme.radiusLarge; border.color: Theme.border }
                    contentItem: ColumnLayout {
                        spacing: Theme.spacingMd
                        Label { text: "КБЖУ на одну порцию"; font.pixelSize: Theme.fontSubtitle; color: Theme.textPrimary; font.bold: true }
                        GridLayout {
                            columns: 2
                            Layout.fillWidth: true
                            Label { text: "Калории (ккал)" }
                            TextField { id: caloriesField; text: "0"; Layout.fillWidth: true; inputMethodHints: Qt.ImhFormattedNumbersOnly }
                            Label { text: "Белки (г)" }
                            TextField { id: proteinsField; text: "0"; Layout.fillWidth: true; inputMethodHints: Qt.ImhFormattedNumbersOnly }
                            Label { text: "Жиры (г)" }
                            TextField { id: fatsField; text: "0"; Layout.fillWidth: true; inputMethodHints: Qt.ImhFormattedNumbersOnly }
                            Label { text: "Углеводы (г)" }
                            TextField { id: carbsField; text: "0"; Layout.fillWidth: true; inputMethodHints: Qt.ImhFormattedNumbersOnly }
                        }
                    }
                }

                Frame {
                    Layout.fillWidth: true
                    padding: Theme.spacingLg
                    background: Rectangle { color: Theme.surface; radius: Theme.radiusLarge; border.color: Theme.border }
                    contentItem: ColumnLayout {
                        spacing: Theme.spacingMd
                        Label { text: "Инструкция приготовления"; font.pixelSize: Theme.fontSubtitle; color: Theme.textPrimary; font.bold: true }
                        TextArea { id: instructionsField; Layout.fillWidth: true; Layout.preferredHeight: 180; wrapMode: TextEdit.Wrap; placeholderText: "Опишите процесс приготовления"; padding: 10; background: Rectangle { color: Theme.surface; radius: Theme.radiusMedium; border.width: 1; border.color: instructionsField.activeFocus ? Theme.primary : Theme.border } }
                    }
                }
            }
        }
        Label { visible: page.errorMessage.length > 0; text: page.errorMessage; color: Theme.danger; Layout.fillWidth: true; wrapMode: Text.Wrap }
        RowLayout {
            Layout.fillWidth: true
            AppButton { variant: "outline"; text: "Отмена"; onClicked: page.cancelEditing() }
            Item { Layout.fillWidth: true }
            AppButton { text: "Сохранить рецепт"; enabled: page.ready; onClicked: { forceActiveFocus(); page.saveRecipe() } }
        }
    }
}
