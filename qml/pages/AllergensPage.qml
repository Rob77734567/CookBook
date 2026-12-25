
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import CookBook
import "../components"

Page {
    id: page

    title: "Аллергены"
    font.family: Theme.fontFamily

    property var allAllergens: []
    property var userAllergens: []
    property var filteredAllergens: []
    property bool onlySelected: false

    background: Rectangle {
        color: Theme.background
    }

    // =============================================
    // Загрузка данных
    // =============================================

    function loadAllergens() {
        allAllergens = recipeModel.getAllAllergens()
        userAllergens = recipeModel.getUserAllergens()

        updateSearch()
    }

    // =============================================
    // Проверка выбранного аллергена
    // =============================================

    function isSelected(allergenId) {
        for (let i = 0; i < userAllergens.length; i++) {
            if (userAllergens[i].id === allergenId) {
                return true
            }
        }

        return false
    }

    // =============================================
    // Поиск без учёта регистра
    // =============================================

    function updateSearch() {
        let search = searchField.text.trim().toLowerCase()
        let result = []

        for (let i = 0; i < allAllergens.length; i++) {
            let allergen = allAllergens[i]

            if (allergen.name.toLowerCase().includes(search)
                    && (!onlySelected || isSelected(allergen.id))) {
                result.push(allergen)
            }
        }

        filteredAllergens = result
    }

    // =============================================
    // Изменение ограничения
    // =============================================

    function toggleAllergen(allergenId) {
        let success

        if (isSelected(allergenId)) {
            success = recipeModel.removeUserAllergen(allergenId)
        } else {
            success = recipeModel.addUserAllergen(allergenId)
        }

        if (!success) {
            errorDialog.open()
        }

        loadAllergens()
    }

    // =============================================
    // Сброс ограничений
    // =============================================

    function resetAllergens() {
        let selected = userAllergens.slice()
        let success = true

        for (let i = 0; i < selected.length; i++) {
            if (!recipeModel.removeUserAllergen(selected[i].id)) {
                success = false
            }
        }

        loadAllergens()

        if (!success) {
            errorDialog.open()
        }
    }

    StackView.onActivated: loadAllergens()

    Component.onCompleted: {
        loadAllergens()
    }

    Connections {
        target: recipeModel

        function onAllergensChanged() {
            page.loadAllergens()
        }
    }

    // =============================================
    // Основной интерфейс
    // =============================================

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.pageMargin

        spacing: 16

        // =========================================
        // Заголовок
        // =========================================

        RowLayout {
            Layout.fillWidth: true

            spacing: 16

            Label {
                text: "Аллергены"

                font.pixelSize: Theme.fontHeading
                font.bold: true

                color: Theme.textPrimary

                Layout.fillWidth: true
            }
        }

        Label {
            text: "Выберите аллергены, которые необходимо "
                  + "исключить из каталога рецептов."

            color: Theme.textSecondary

            font.pixelSize: Theme.fontBody

            wrapMode: Text.WordWrap

            Layout.fillWidth: true
        }

        // =========================================
        // Счётчик ограничений
        // =========================================

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 100

            radius: Theme.radiusLarge
            color: Theme.surface

            border.color: Theme.border

            RowLayout {
                anchors.fill: parent
                anchors.margins: 18

                spacing: 16

                ColumnLayout {
                    Layout.fillWidth: true

                    spacing: 6

                    Label {
                        text: "Выбрано ограничений"

                        color: Theme.textSecondary
                        font.pixelSize: 14
                    }

                    Label {
                        text: page.userAllergens.length
                              + " из "
                              + page.allAllergens.length

                        color: Theme.primary

                        font.pixelSize: 28
                        font.bold: true
                    }
                }

                AppButton {
                    text: "Сбросить"
                    variant: "outline"
                    enabled: page.userAllergens.length > 0
                    onClicked: resetDialog.open()
                }
            }
        }

        // =========================================
        // Поиск
        // =========================================

        TextField {
            id: searchField

            Layout.fillWidth: true
            Layout.preferredHeight: 48

            placeholderText: "Поиск аллергена..."

            color: Theme.textPrimary
            placeholderTextColor: Theme.textMuted

            selectionColor: Theme.primary
            selectedTextColor: Theme.surface

            font.pixelSize: Theme.fontBody

            leftPadding: 16
            rightPadding: 16

            background: Rectangle {
                radius: Theme.radiusMedium

                color: Theme.surface

                border.color: searchField.activeFocus
                              ? Theme.primary
                              : Theme.border
            }

            onTextChanged: page.updateSearch()
        }

        CheckBox {
            text: "Только выбранные аллергены"
            checked: page.onlySelected
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            palette.windowText: Theme.textPrimary
            palette.highlight: Theme.primary
            onToggled: {
                page.onlySelected = checked
                page.updateSearch()
            }
        }

        // =========================================
        // Список аллергенов
        // =========================================

        ListView {
            id: allergenList

            Layout.fillWidth: true
            Layout.fillHeight: true

            clip: true
            spacing: 10

            model: page.filteredAllergens

            ScrollBar.vertical: ScrollBar {}

            delegate: Rectangle {
                id: allergenCard

                required property var modelData

                property bool selected:
                    page.isSelected(modelData.id)

                width: allergenList.width - 12
                height: 76

                radius: Theme.radiusLarge

                color: selected
                       ? Theme.primaryLight
                       : Theme.surface

                border.color: selected
                              ? Theme.primary
                              : Theme.border

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 16

                    spacing: 12

                    ColumnLayout {
                        Layout.fillWidth: true

                        spacing: 6

                        Label {
                            text: allergenCard.modelData.name

                            color: Theme.textPrimary

                            font.pixelSize: 17
                            font.bold: true

                            Layout.fillWidth: true

                            elide: Text.ElideRight
                        }

                        Label {
                            text: allergenCard.selected
                                  ? "Исключается из каталога"
                                  : "Не исключается"

                            color: allergenCard.selected
                                   ? Theme.primary
                                   : Theme.textSecondary

                            font.pixelSize: 13
                        }
                    }

                    Switch {
                        id: allergenSwitch

                        checked: allergenCard.selected

                        indicator: Rectangle {
                            implicitWidth: 48
                            implicitHeight: 28

                            x: allergenSwitch.leftPadding

                            y: parent.height / 2
                               - height / 2

                            radius: Theme.radiusLarge

                            color: allergenSwitch.checked
                                   ? Theme.primary
                                   : Theme.disabled

                            Behavior on color {
                                ColorAnimation {
                                    duration: Theme.animationNormal
                                }
                            }

                            Rectangle {
                                width: 22
                                height: 22

                                radius: 11

                                y: 3

                                x: allergenSwitch.checked
                                   ? parent.width - width - 3
                                   : 3

                                color: Theme.surface

                                Behavior on x {
                                    NumberAnimation {
                                        duration: Theme.animationNormal
                                    }
                                }
                            }
                        }

                        onClicked: {
                            page.toggleAllergen(
                                allergenCard.modelData.id
                            )

                            checked = Qt.binding(function() {
                                return allergenCard.selected
                            })
                        }
                    }
                }
            }

            Label {
                anchors.centerIn: parent

                visible: allergenList.count === 0

                text: page.onlySelected ? "Нет выбранных аллергенов по этому запросу"
                                        : "Аллергены не найдены"

                color: Theme.textSecondary
                font.pixelSize: 16
            }
        }

        // =========================================
        // Информационное сообщение
        // =========================================

        Rectangle {
            Layout.fillWidth: true

            implicitHeight: warningText.implicitHeight + 28

            radius: Theme.radiusMedium

            color: Theme.warningLight

            border.color: Theme.border

            Label {
                id: warningText

                anchors.fill: parent
                anchors.margins: 14

                text: "Настройки сохраняются автоматически. "
                      + "Фильтрация учитывает только известные "
                      + "аллергены в базе данных и не гарантирует "
                      + "безопасность блюда."

                color: Theme.textSecondary

                font.pixelSize: 13

                wrapMode: Text.WordWrap
            }
        }
    }

    // =============================================
    // Подтверждение сброса
    // =============================================

    Dialog {
        id: resetDialog

        anchors.centerIn: parent

        title: "Сброс ограничений"

        modal: true

        standardButtons: Dialog.Yes | Dialog.No

        contentItem: Label {
            text: "Удалить все выбранные ограничения?"

            color: Theme.textPrimary

            wrapMode: Text.WordWrap

            padding: 16
        }

        onAccepted: page.resetAllergens()
    }

    // =============================================
    // Сообщение об ошибке
    // =============================================

    Dialog {
        id: errorDialog

        anchors.centerIn: parent

        title: "Ошибка сохранения"

        modal: true

        standardButtons: Dialog.Ok

        contentItem: Label {
            text: "Не удалось сохранить ограничения. "
                  + "Попробуйте ещё раз."

            color: Theme.textPrimary

            wrapMode: Text.WordWrap

            padding: 16
        }
    }
}
