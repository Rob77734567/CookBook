
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import CookBook
import "../components"

Page {
    id: page
    font.family: Theme.fontFamily

    property var allIngredients: []
    property var userIngredients: []

    property string searchText: ""
    property string selectedCategory: ""
    property bool onlyAvailable: false
    readonly property var categories: ["Все категории"].concat(
        Array.from(new Set(allIngredients.map(function(item) {
            return item.category || "Прочее"
        }))).sort())
    readonly property var filteredIngredients: allIngredients.filter(function(item) {
        return page.matchesSearch(item.name)
            && (!page.selectedCategory || (item.category || "Прочее") === page.selectedCategory)
            && (!page.onlyAvailable || page.hasIngredient(item.id))
    })

    background: Rectangle {
        color: Theme.background
    }

    // Загрузка данных
    function refreshData() {
        allIngredients = recipeModel.getAllIngredients()
        userIngredients = recipeModel.getUserIngredients()
    }

    // Проверка наличия продукта
    function hasIngredient(id) {
        for (let i = 0; i < userIngredients.length; ++i) {
            if (userIngredients[i].id === id)
                return true
        }

        return false
    }

    // Поиск продукта
    function matchesSearch(name) {
        if (searchText.trim() === "")
            return true

        return name.toLowerCase().includes(
            searchText.trim().toLowerCase()
        )
    }

    StackView.onActivated: refreshData()

    Component.onCompleted: {
        refreshData()
    }

    Connections {
        target: recipeModel

        function onIngredientsChanged() {
            page.refreshData()
        }
    }

    IngredientDialog {
        id: ingredientDialog
        addToUserProductsByDefault: true

        onIngredientUpdated: function(ingredientId) { page.refreshData() }

        onIngredientCreated: function(ingredientId) {
            page.searchText = ""
            page.refreshData()
        }
    }

    Dialog {
        id: errorDialog
        title: "Ошибка"
        modal: true
        anchors.centerIn: parent
        width: Math.min(440, page.width - 32)
        standardButtons: Dialog.Ok
        property string message: ""
        contentItem: Label {
            text: errorDialog.message
            wrapMode: Text.WordWrap
        }
    }

    function showError(message) {
        errorDialog.message = message
        errorDialog.open()
    }

    function requestDelete(id, name) {
        let count = recipeModel.getIngredientUsageCount(id)
        if (count < 0) {
            showError("Не удалось проверить использование ингредиента.")
            return
        }
        if (count > 0) {
            showError("Ингредиент используется в рецептах: " + count
                      + ". Сначала удалите его из состава этих рецептов.")
            return
        }
        deleteDialog.ingredientId = id
        deleteDialog.ingredientName = name
        deleteDialog.open()
    }

    Dialog {
        id: deleteDialog
        title: "Удаление ингредиента"
        modal: true
        anchors.centerIn: parent
        width: Math.min(440, page.width - 32)
        standardButtons: Dialog.Yes | Dialog.No
        property int ingredientId: -1
        property string ingredientName: ""
        contentItem: Label {
            text: "Удалить «" + deleteDialog.ingredientName
                  + "» из справочника и списка домашних продуктов?"
            wrapMode: Text.WordWrap
        }
        onAccepted: {
            if (!recipeModel.deleteIngredient(ingredientId)) {
                let message = recipeModel.lastError()
                Qt.callLater(function() {
                    page.showError(message || "Не удалось удалить ингредиент.")
                })
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.pageMargin

        spacing: Theme.spacingLg

        // Заголовок
        Label {
            text: "Мои продукты"

            font.pixelSize: Theme.fontHeading
            font.bold: true

            color: Theme.textPrimary
        }

        Label {
            text: "Отметьте продукты, которые есть у вас дома"

            color: Theme.textSecondary
            font.pixelSize: Theme.fontBody
        }

        // Счётчик продуктов
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 65

            radius: Theme.radiusLarge
            color: Theme.primaryLight

            RowLayout {
                anchors.fill: parent
                anchors.margins: 16

                Label {
                    text: "✓"

                    color: Theme.primary
                    font.pixelSize: 24
                    font.bold: true
                }

                ColumnLayout {
                    spacing: 2

                    Label {
                        text: "Выбрано продуктов"

                        color: Theme.primary
                        font.pixelSize: 12
                    }

                    Label {
                        text: page.userIngredients.length

                        color: Theme.primary
                        font.pixelSize: Theme.fontSubtitle
                        font.bold: true
                    }
                }
            }
        }

        // Поиск
        TextField {
            Layout.fillWidth: true

            placeholderText: "Поиск продукта..."
            text: page.searchText

            onTextChanged: {
                page.searchText = text
            }

            background: Rectangle {
                radius: Theme.radiusMedium
                color: Theme.surface
                border.color: Theme.border
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Label {
                text: "Список продуктов"
                font.pixelSize: Theme.fontSubtitle
                font.bold: true
                color: Theme.textPrimary
                Layout.fillWidth: true
            }

            AppButton {
                text: "+ Добавить ингредиент"
                onClicked: ingredientDialog.openForCreate()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            ComboBox {
                Layout.fillWidth: true
                model: page.categories
                currentIndex: Math.max(0, page.categories.indexOf(page.selectedCategory))
                onActivated: page.selectedCategory = index === 0 ? "" : currentText
            }
            CheckBox {
                text: "Только мои продукты"
                checked: page.onlyAvailable
                onToggled: page.onlyAvailable = checked
            }
        }

        // Список продуктов
        ListView {
            id: ingredientList

            Layout.fillWidth: true
            Layout.fillHeight: true

            clip: true
            spacing: Theme.spacingSm
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            model: page.filteredIngredients

            delegate: Rectangle {
                id: ingredientCard

                required property var modelData

                property bool selected: page.hasIngredient(
                    modelData.id
                )


                width: ingredientList.width
                height: 76

                radius: Theme.radiusMedium

                color: selected ? Theme.successLight : Theme.surface

                border.width: selected ? 1.5 : 1

                border.color: selected
                              ? Theme.primary
                              : Theme.border

                // Содержимое карточки
                Item {
                    anchors.fill: parent
                    anchors.margins: 16

                    // Название и категория
                    ColumnLayout {
                        anchors.left: parent.left
                        anchors.right: ingredientActions.left
                        anchors.rightMargin: 15
                        anchors.verticalCenter: parent.verticalCenter

                        spacing: 3

                        Label {
                            text: ingredientCard.modelData.name

                            color: Theme.textPrimary
                            font.pixelSize: Theme.fontBody
                            font.bold: true

                            Layout.fillWidth: true

                            elide: Text.ElideRight
                        }

                        Label {
                            text: ingredientCard.modelData.category

                            color: Theme.textSecondary
                            font.pixelSize: Theme.fontCaption

                            Layout.fillWidth: true

                            elide: Text.ElideRight
                        }
                    }

                    RowLayout {
                        id: ingredientActions
                        anchors.right: ingredientCheck.left
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 6

                        AppButton {
                            text: "Редактировать"
                             variant: "secondary"
                             compact: true
                            onClicked: ingredientDialog.openForEdit(
                                ingredientCard.modelData.id
                            )
                        }

                        AppButton {
                            text: "Удалить"
                             compact: true
                            variant: "danger"
                            onClicked: page.requestDelete(
                                ingredientCard.modelData.id,
                                ingredientCard.modelData.name
                            )
                        }
                    }

                    // Галочка всегда справа
                    CheckBox {
                        id: ingredientCheck

                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter

                        checked: ingredientCard.selected

                        onToggled: {
                            let success

                            if (checked) {
                                success = recipeModel.addUserIngredient(
                                    ingredientCard.modelData.id
                                )
                            } else {
                                success = recipeModel.removeUserIngredient(
                                    ingredientCard.modelData.id
                                )
                            }

                            if (!success) {
                                page.refreshData()
                                checked = Qt.binding(function() { return ingredientCard.selected })
                                page.showError("Не удалось изменить список продуктов.")
                            }
                        }
                    }
                }

                Behavior on color {
                    ColorAnimation {
                        duration: 120
                    }
                }
            }

            Label {
                anchors.centerIn: parent

                visible: page.filteredIngredients.length === 0

                text: "Продукты не найдены"
                color: Theme.textSecondary
            }
        }

        // Подбор рецептов
        Label {
            text: "Подбор рецептов"

            font.pixelSize: Theme.fontSubtitle
            font.bold: true

            color: Theme.textPrimary
        }

        AppButton {
            Layout.fillWidth: true

            text: "Показать подходящие рецепты"

            enabled: page.userIngredients.length > 0

            onClicked: {
                recipeModel.filterRecipes(false)
                if (page.StackView.view) page.StackView.view.pop()
            }
        }

        AppButton {
            Layout.fillWidth: true

            text: "Только рецепты со всеми продуктами"
            variant: "secondary"

            enabled: page.userIngredients.length > 0

            onClicked: {
                recipeModel.filterRecipes(true)
                if (page.StackView.view) page.StackView.view.pop()
            }
        }

        AppButton {
            Layout.fillWidth: true

            text: "Сбросить фильтр"
            variant: "ghost"

            onClicked: {
                recipeModel.clearFilter()
                if (page.StackView.view) page.StackView.view.pop()
            }
        }
    }
}
