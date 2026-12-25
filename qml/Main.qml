
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import CookBook
import "components"

ApplicationWindow {
    id: window

    visible: true

    width: 1100
    height: 800

    minimumWidth: 960
    minimumHeight: 650

    title: "CookBook"
    color: Theme.background

    property var categories: []

    property string searchText: ""
    property int selectedCategoryId: -1
    property int minCookingTime: 0
    property int maxCookingTime: 0
    property bool ascending: true
    property string selectedDifficulty: ""
    property string selectedSort: "title"

    property bool filtersActive: false
    property int allergenCount: 0

    function updateAllergenCount() {
        allergenCount = recipeModel.getUserAllergens().length
    }

    Connections {
        target: recipeModel

        function onAllergensChanged() {
            window.updateAllergenCount()
        }
    }

    function loadCategories() {
        categories = recipeModel.getAllCategories()
    }

    function updateFilters() {
        filtersActive =
            searchText.trim() !== "" ||
            selectedCategoryId !== -1 ||
            minCookingTime !== 0 ||
            maxCookingTime !== 0 ||
            !ascending ||
            selectedDifficulty !== "" ||
            selectedSort !== "title"

        recipeModel.applyFilters(
            searchText,
            selectedCategoryId,
            minCookingTime,
            maxCookingTime,
            selectedDifficulty,
            selectedSort + (ascending ? "" : "Desc")
        )
    }

    function resetFilters() {
        searchText = ""
        selectedCategoryId = -1
        minCookingTime = 0
        maxCookingTime = 0
        ascending = true
        selectedDifficulty = ""
        selectedSort = "title"

        recipeModel.clearFilter()

        filtersActive = false
    }

    Component.onCompleted: {
        loadCategories()
        updateAllergenCount()
    }

    property string activeSection: "catalog"
    property int favoritesRevision: 0

    function navigate(section, file) {
        if (stack.busy) return
        stack.pop(null, StackView.Immediate)
        activeSection = section
        if (file !== "")
            stack.push(Qt.resolvedUrl(file))
    }

    Connections {
        target: recipeModel
        function onFavoritesChanged() { window.favoritesRevision++ }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            visible: !(stack.currentItem && stack.currentItem.objectName === "recipeEditor")
            Layout.preferredWidth: Theme.sidebarWidth
            Layout.fillHeight: true
            color: Theme.sidebar

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacingLg
                spacing: Theme.spacingMd

                Label {
                    text: "CookBook"
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontTitle
                    font.bold: true
                    color: Theme.sidebarText
                }
                Label {
                    text: "ВАША КНИГА РЕЦЕПТОВ"
                    color: Theme.sidebarMuted
                    font.pixelSize: Theme.fontCaption
                }
                Item { Layout.preferredHeight: 16 }
                Repeater {
                    model: [
                        { key: "catalog", label: "▦  Каталог", file: "" },
                        { key: "favorites", label: "♡  Избранное", file: "pages/FavoritesPage.qml" },
                        { key: "products", label: "▤  Мои продукты", file: "pages/MyProductsPage.qml" },
                        { key: "allergens", label: "!  Аллергены", file: "pages/AllergensPage.qml" }
                    ]
                    delegate: Button {
                        id: navButton
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 46
                        hoverEnabled: true
                        text: modelData.label + (modelData.key === "allergens" && window.allergenCount > 0 ? " (" + window.allergenCount + ")" : "")
                        contentItem: Label {
                            text: navButton.text
                            color: Theme.sidebarText
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontBody
                            verticalAlignment: Text.AlignVCenter
                            leftPadding: 8
                        }
                        background: Rectangle {
                            radius: Theme.radiusMedium
                            color: window.activeSection === navButton.modelData.key ? Theme.sidebarActive : navButton.hovered ? Theme.sidebarHover : "transparent"
                        }
                        onClicked: window.navigate(modelData.key, modelData.file)
                    }
                }
                Item { Layout.fillHeight: true }
                AppButton {
                    Layout.fillWidth: true
                    text: "Новый рецепт"
                    iconText: "+"
                    variant: "secondary"
                    onClicked: if (!stack.busy) stack.push(Qt.resolvedUrl("pages/RecipeEditorPage.qml"), { recipeId: -1 })
                }
            }
        }
        StackView {
            id: stack
            Layout.fillWidth: true
            Layout.fillHeight: true
            initialItem: catalogComponent
            pushEnter: Transition {}
            pushExit: Transition {}
            popEnter: Transition {}
            popExit: Transition {}
            replaceEnter: Transition {}
            replaceExit: Transition {}
            onDepthChanged: if (depth === 1) window.activeSection = "catalog"
        }
    }

    Component {
        id: catalogComponent

        Page {
            id: catalogPage

            function resetCatalogFilters() {
                searchField.text = ""
                categoryBox.currentIndex = 0
                difficultyBox.currentIndex = 0
                minTimeField.text = ""
                maxTimeField.text = ""
                sortBox.currentIndex = 0
                window.resetFilters()
            }

            background: Rectangle {
                color: Theme.background
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.pageMargin

                spacing: Theme.spacingMd

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Label {
                        text: "Что приготовим?"
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontHeading
                        font.bold: true
                        color: Theme.textPrimary
                    }
                    Label {
                        text: "Найдите рецепт на любой случай"
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontBody
                    }
                }

                // =================================
                // Поиск
                // =================================

                TextField {
                    id: searchField

                    Layout.fillWidth: true

                    implicitHeight: Theme.inputHeight
                    placeholderText: "Поиск рецептов по названию..."
                    placeholderTextColor: Theme.textMuted

                    color: Theme.textPrimary
                    font.pixelSize: 15

                    text: window.searchText

                    selectionColor: Theme.primaryLight
                    selectedTextColor: Theme.textPrimary

                    onTextChanged: {
                        window.searchText = text
                        window.updateFilters()
                    }

                    background: Rectangle {
                        radius: 11

                        color: Theme.surface

                        border.color: searchField.activeFocus
                                      ? Theme.primary
                                      : Theme.border

                        border.width: 1
                    }
                }

                // =================================
                // Фильтры
                // =================================

                Label {
                    text: "Фильтры"

                    font.pixelSize: 19
                    font.bold: true

                    color: Theme.textPrimary
                }

                GridLayout {
                    Layout.fillWidth: true

                    columns: width >= 1000 ? 4 : 2
                    rowSpacing: 12
                    columnSpacing: 14

                    // Категория
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 5

                        Label {
                            text: "Категория"

                            color: Theme.textSecondary
                            font.pixelSize: 14
                        }

                        ComboBox {
                            id: categoryBox
                            font.pixelSize: 14

                            Layout.fillWidth: true

                            textRole: "text"
                            valueRole: "value"

                            model: {
                                let result = [
                                    {
                                        text: "Все категории",
                                        value: -1
                                    }
                                ]

                                for (let i = 0;
                                     i < window.categories.length;
                                     ++i) {
                                    result.push({
                                        text: window.categories[i].name,
                                        value: window.categories[i].id
                                    })
                                }

                                return result
                            }

                            onActivated: {
                                window.selectedCategoryId = currentValue
                                window.updateFilters()
                            }
                        }
                    }

                    // Сложность
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 5

                        Label {
                            text: "Сложность"

                            color: Theme.textSecondary
                            font.pixelSize: 14
                        }

                        ComboBox {
                            id: difficultyBox
                            font.pixelSize: 14

                            Layout.fillWidth: true

                            model: [
                                "Любая",
                                "Легко",
                                "Средне",
                                "Сложно"
                            ]

                            onActivated: {
                                window.selectedDifficulty =
                                    currentIndex === 0
                                    ? ""
                                    : currentText

                                window.updateFilters()
                            }
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Label { text: "Время приготовления, мин."; color: Theme.textSecondary; font.pixelSize: 14 }
                        RowLayout {
                            TextField {
                                id: minTimeField
                                font.pixelSize: 14
                                Layout.fillWidth: true
                                Layout.preferredWidth: 100
                                Layout.preferredHeight: 25
                                Layout.minimumWidth: 0
                                placeholderText: "От"
                                color: Theme.textPrimary
                                placeholderTextColor: Theme.textSecondary
                                background: Rectangle {
                                    color: "#FFFFFF"
                                    radius: Theme.radiusMedium
                                    border.color: parent.activeFocus ? Theme.borderActive : Theme.border
                                    implicitHeight: Theme.inputHeight
                                }
                                validator: IntValidator { bottom: 1; top: 99999 }
                                onTextEdited: { window.minCookingTime = Number(text) || 0; window.updateFilters() }
                            }
                            TextField {
                                id: maxTimeField
                                font.pixelSize: 14
                                Layout.fillWidth: true
                                Layout.preferredWidth: 100
                                Layout.preferredHeight: 25
                                Layout.minimumWidth: 0
                                placeholderText: "До"
                                color: Theme.textPrimary
                                placeholderTextColor: Theme.textSecondary
                                background: Rectangle {
                                    color: "#FFFFFF"
                                    radius: Theme.radiusMedium
                                    border.color: parent.activeFocus ? Theme.borderActive : Theme.border
                                    implicitHeight: Theme.inputHeight
                                }
                                validator: IntValidator { bottom: 1; top: 99999 }
                                onTextEdited: { window.maxCookingTime = Number(text) || 0; window.updateFilters() }
                            }
                        }
                        Label {
                            visible: window.maxCookingTime > 0 && window.minCookingTime > window.maxCookingTime
                            text: "От должно быть не больше До"
                            color: Theme.danger
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        Label { text: "Сортировка"; color: Theme.textSecondary; font.pixelSize: 14 }
                        RowLayout {
                            ComboBox {
                                id: sortBox
                                font.pixelSize: 14
                                Layout.fillWidth: true
                                model: ["По названию", "По длительности", "По калорийности"]
                                onActivated: { window.selectedSort = ["title", "cookingTime", "calories"][currentIndex]; window.updateFilters() }
                            }
                            AppButton {
                                compact: true
                                variant: "outline"
                                text: window.ascending ? "↑" : "↓"
                                onClicked: { window.ascending = !window.ascending; window.updateFilters() }
                            }
                        }
                    }
                }

                // Активные ограничения по аллергенам
                Rectangle {
                    visible: window.allergenCount > 0
                    Layout.fillWidth: true
                    implicitHeight: allergenInfo.implicitHeight + 24
                    radius: 10
                    color: Theme.warningLight
                    border.color: Theme.warning

                    RowLayout {
                        id: allergenInfo
                        anchors.fill: parent
                        anchors.margins: 12

                        Label {
                            Layout.fillWidth: true
                            text: "Фильтрация по аллергенам активна. "
                                  + "Выбрано ограничений: "
                                  + window.allergenCount
                            color: Theme.textPrimary
                            wrapMode: Text.WordWrap
                        }

                        Button {
                            text: "Настроить"
                            onClicked: window.navigate("allergens", "pages/AllergensPage.qml")
                        }
                    }
                }

                // =================================
                // Результаты поиска
                // =================================

                RowLayout {
                    Layout.fillWidth: true

                    Label {
                        text: "Каталог рецептов"

                        font.pixelSize: 21
                        font.bold: true

                        color: Theme.textPrimary
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Label {
                        text: "Найдено: " + recipeGrid.count

                        color: Theme.textSecondary
                        font.pixelSize: 16
                    }

                    Button {
                        id: resetButton
                        font.pixelSize: 14

                        visible: window.filtersActive

                        text: "Сбросить фильтры"

                        contentItem: Text {
                            text: resetButton.text

                            color: Theme.textPrimary

                            font: resetButton.font

                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }

                        background: Rectangle {
                            radius: 7

                            color: resetButton.down
                                   ? "#E1E8E3"
                                   : "#FFFFFF"

                            border.color: "#D5DDD8"
                        }

                        onClicked: {
                            catalogPage.resetCatalogFilters()
                        }
                    }
                }

                // =================================
                // Карточки рецептов
                // =================================

                GridView {
                    id: recipeGrid

                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    cellWidth: width / Math.max(1, Math.floor(width / (Theme.cardWidth + Theme.spacingMd)))
                    cellHeight: 360 + Theme.spacingMd

                    clip: true

                    model: recipeModel

                    delegate: Item {
                        id: recipeDelegate
                        required property int recipeId
                        required property string title
                        required property string description
                        required property string imagePath
                        required property string difficulty
                        required property int cookingTime
                        required property int servings
                        required property real calories
                        width: recipeGrid.cellWidth
                        height: recipeGrid.cellHeight
                        RecipeCard {
                        id: recipeCard
                        recipeId: recipeDelegate.recipeId
                        title: recipeDelegate.title
                        description: recipeDelegate.description
                        imagePath: recipeDelegate.imagePath
                        difficulty: recipeDelegate.difficulty
                        cookingTime: recipeDelegate.cookingTime
                        servings: recipeDelegate.servings
                        calories: recipeDelegate.calories
                        width: recipeGrid.cellWidth - Theme.spacingMd
                        height: recipeGrid.cellHeight - Theme.spacingMd
                        favorite: {
                            window.favoritesRevision
                            return recipeModel.isFavorite(recipeId)
                        }
                        onOpenRequested: function(id) {
                            if (!stack.busy)
                                stack.push(Qt.resolvedUrl("pages/RecipePage.qml"), { recipeId: id })
                        }
                        onFavoriteRequested: function(id) {
                            recipeModel.toggleFavorite(id)
                        }
                    }
                    }
                    ScrollBar.vertical: ScrollBar { }
                }

                // Пустой результат
                Label {
                    Layout.alignment: Qt.AlignHCenter

                    visible: recipeGrid.count === 0

                    text: "Ничего не найдено. Попробуйте изменить фильтры."

                    color: Theme.textSecondary
                    font.pixelSize: 15
                }
            }
        }
    }
}
