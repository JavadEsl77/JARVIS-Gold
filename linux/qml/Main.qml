pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

ApplicationWindow {
    id: window
    width: marketController.initialGeometry.valid ? marketController.initialGeometry.width : 520
    height: marketController.initialGeometry.valid ? marketController.initialGeometry.height : 800
    minimumWidth: 480
    minimumHeight: 740
    visible: false
    color: "transparent"
    flags: Qt.FramelessWindowHint | Qt.Tool | Qt.WindowStaysOnBottomHint
    title: "J.A.R.V.I.S Gold"

    property var preferences: marketController.settings
    property color accent: accentFor(preferences.theme || "gold")
    property color emerald: "#37D7A0"
    property color danger: "#F06D78"
    property color ink: "#F4F6FA"
    property color muted: "#96A0B2"
    property color panel: "#C9161B24"
    property color panelStrong: "#EE111720"
    property color hairline: "#35FFFFFF"
    readonly property int visibleCoinCount: 1
        + (visibleItem("coinNim") ? 1 : 0)
        + (visibleItem("coinRob") ? 1 : 0)
        + (visibleItem("coinGhadim") ? 1 : 0)
        + (visibleItem("coinParsian") ? 1 : 0)
        + (visibleItem("coinArzesh") ? 1 : 0)
        + (visibleItem("coinHobab") ? 1 : 0)
    readonly property bool denseLayout: visibleItem("coins") && visibleCoinCount > 4

    function accentFor(key) {
        const colors = {
            gold: "#F6B91F", emerald: "#2FD29A", ruby: "#EA5B70",
            ocean: "#3AA7FF", violet: "#A970FF", silver: "#B8C2D1",
            rose: "#E6A1A7"
        }
        return colors[key] || colors.gold
    }

    function value(key, fallback) {
        const data = marketController.market
        return data && data[key] !== undefined ? data[key] : fallback
    }

    function visibleItem(key) {
        const items = preferences.visibility
        return !items || items[key] === undefined ? true : items[key]
    }

    function changeValue(key) {
        const fallback = { text: "—", positive: true, available: false }
        return value(key, fallback)
    }

    Component.onCompleted: {
        if (marketController.initialGeometry.valid) {
            window.x = marketController.initialGeometry.x
            window.y = marketController.initialGeometry.y
        }
    }

    onXChanged: geometryTimer.restart()
    onYChanged: geometryTimer.restart()
    onWidthChanged: geometryTimer.restart()
    onHeightChanged: geometryTimer.restart()

    Timer {
        id: geometryTimer
        interval: 600
        onTriggered: marketController.saveWindowGeometry(window.x, window.y, window.width, window.height)
    }

    Connections {
        target: marketController
        function onSettingsChanged() { window.preferences = marketController.settings }
        function onMarketChanged() { trendCanvas.requestPaint() }
    }

    FontLoader { id: vazir; source: "qrc:/fonts/vazirmatn-ui-regular.ttf" }

    ListModel {
        id: themeModel
        ListElement { keyName: "gold"; name: "طلایی"; accentColor: "#F6B91F" }
        ListElement { keyName: "emerald"; name: "زمردی"; accentColor: "#2FD29A" }
        ListElement { keyName: "ruby"; name: "یاقوتی"; accentColor: "#EA5B70" }
        ListElement { keyName: "ocean"; name: "آبی اقیانوسی"; accentColor: "#3AA7FF" }
        ListElement { keyName: "violet"; name: "بنفش"; accentColor: "#A970FF" }
        ListElement { keyName: "silver"; name: "نقره‌ای"; accentColor: "#B8C2D1" }
        ListElement { keyName: "rose"; name: "رزگلد"; accentColor: "#E6A1A7" }
    }

    component LabelText: Text {
        font.family: vazir.name
        font.pixelSize: 12
        color: window.muted
        horizontalAlignment: Text.AlignRight
        verticalAlignment: Text.AlignVCenter
        renderType: Text.NativeRendering
    }

    component ValueText: Text {
        font.family: vazir.name
        font.pixelSize: 18
        color: window.ink
        horizontalAlignment: Text.AlignRight
        verticalAlignment: Text.AlignVCenter
        renderType: Text.NativeRendering
    }

    component GlassCard: Rectangle {
        radius: 15
        color: window.panel
        border.width: 1
        border.color: window.hairline
    }

    component IconButton: Button {
        id: iconButton
        property string hint: ""
        implicitWidth: 38
        implicitHeight: 38
        hoverEnabled: true
        font.family: vazir.name
        font.pixelSize: 18
        contentItem: Text {
            text: iconButton.text
            color: iconButton.hovered ? window.ink : window.muted
            font: iconButton.font
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 11
            color: iconButton.hovered ? "#18FFFFFF" : "transparent"
            border.width: iconButton.hovered ? 1 : 0
            border.color: window.hairline
        }
        ToolTip.visible: hovered && hint.length > 0
        ToolTip.text: hint
    }

    component MarketCard: GlassCard {
        id: marketCard
        property string label: ""
        property string marketValue: "—"
        property var changeData: ({ text: "—", positive: true, available: false })
        implicitHeight: window.denseLayout ? 68 : 75

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: window.denseLayout ? 9 : 12
            spacing: 3
            LabelText { text: marketCard.label; Layout.fillWidth: true }
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Text {
                    text: marketCard.changeData.text || "—"
                    color: marketCard.changeData.available
                           ? (marketCard.changeData.positive ? window.emerald : window.danger)
                           : window.muted
                    font.family: vazir.name
                    font.pixelSize: 10
                }
                ValueText {
                    text: marketCard.marketValue
                    font.pixelSize: 16
                    Layout.fillWidth: true
                }
            }
        }
    }

    component CoinCard: GlassCard {
        id: coinCard
        property string label: ""
        property string marketValue: "—"
        property var changeData: ({ text: "", positive: true, available: false })
        implicitHeight: window.denseLayout ? 48 : 75
        radius: 13

        RowLayout {
            anchors.fill: parent
            anchors.margins: window.denseLayout ? 7 : 11
            spacing: 7
            Text {
                visible: coinCard.changeData.available
                text: coinCard.changeData.text
                color: coinCard.changeData.positive ? window.emerald : window.danger
                font.family: vazir.name
                font.pixelSize: 9
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                LabelText { text: coinCard.label; Layout.fillWidth: true; font.pixelSize: window.denseLayout ? 10 : 11 }
                ValueText { text: coinCard.marketValue; Layout.fillWidth: true; font.pixelSize: window.denseLayout ? 14 : 15 }
            }
        }
    }

    component SectionTitle: RowLayout {
        id: sectionTitle
        property string title: ""
        Layout.fillWidth: true
        spacing: 8
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#22FFFFFF" }
        Text {
            text: sectionTitle.title
            color: window.accent
            font.family: vazir.name
            font.pixelSize: 14
        }
        Rectangle { Layout.preferredWidth: 4; Layout.preferredHeight: 17; radius: 2; color: window.accent }
    }

    Rectangle {
        id: shell
        anchors.fill: parent
        anchors.margins: 9
        radius: 23
        color: "#F20A0E15"
        border.width: 1
        border.color: "#59636F"
        clip: true

        gradient: Gradient {
            GradientStop { position: 0.0; color: "#F2141923" }
            GradientStop { position: 0.52; color: "#F20A0E15" }
            GradientStop { position: 1.0; color: "#F2070B11" }
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 17
            spacing: window.denseLayout ? 6 : 9

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: window.denseLayout ? 48 : 52

                RowLayout {
                    anchors.fill: parent
                    spacing: 7
                    IconButton { text: "×"; hint: "بستن"; onClicked: window.close() }
                    IconButton {
                        id: settingsButton
                        hint: "تنظیمات"
                        contentItem: Image {
                            source: "qrc:/assets/settings.svg"
                            sourceSize.width: 21
                            sourceSize.height: 21
                            fillMode: Image.PreserveAspectFit
                            opacity: settingsButton.hovered ? 1.0 : 0.82
                        }
                        onClicked: settingsPopup.openWithValues()
                    }
                    Item { Layout.fillWidth: true }
                    ColumnLayout {
                        spacing: 0
                        Layout.alignment: Qt.AlignRight
                        Text {
                            text: "J.A.R.V.I.S  GOLD"
                            color: window.ink
                            font.family: "Sans Serif"
                            font.pixelSize: 17
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1.0
                        }
                        LabelText { text: marketController.lastUpdatedText; font.pixelSize: 9 }
                    }
                    Image {
                        Layout.preferredWidth: 46
                        Layout.preferredHeight: 46
                        source: "qrc:/assets/jarvis-logo-transparent.png"
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                        mipmap: true
                    }
                }

                DragHandler {
                    target: null
                    onActiveChanged: if (active) window.startSystemMove()
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: 20
                LabelText { text: "قیمت‌ها به تومان"; font.pixelSize: 9 }
                Item { Layout.fillWidth: true }
                Rectangle {
                    Layout.preferredWidth: 7; Layout.preferredHeight: 7; radius: 4
                    color: marketController.online ? window.emerald
                                                   : (marketController.stale ? window.accent : window.danger)
                }
                Text {
                    text: marketController.statusText
                    color: marketController.online ? window.emerald
                                                   : (marketController.stale ? window.accent : window.danger)
                    font.family: vazir.name
                    font.pixelSize: 11
                }
            }

            GlassCard {
                visible: window.visibleItem("gold18")
                Layout.fillWidth: true
                Layout.preferredHeight: visible ? (window.denseLayout ? 164 : 178) : 0
                color: "#DC141923"
                border.color: Qt.rgba(window.accent.r, window.accent.g, window.accent.b, 0.60)

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 3
                    radius: 2
                    color: window.accent
                    opacity: 0.72
                }

                GridLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    columns: 2
                    columnSpacing: 12
                    rowSpacing: 3

                    Rectangle {
                        Layout.rowSpan: 3
                        Layout.preferredWidth: 94
                        Layout.preferredHeight: 36
                        radius: 11
                        color: window.changeValue("goldChange").positive ? "#1837D7A0" : "#20F06D78"
                        border.width: 1
                        border.color: window.changeValue("goldChange").positive ? "#5737D7A0" : "#55F06D78"
                        Text {
                            anchors.centerIn: parent
                            text: window.changeValue("goldChange").text
                            color: window.changeValue("goldChange").positive ? window.emerald : window.danger
                            font.family: vazir.name
                            font.pixelSize: 13
                        }
                    }
                    LabelText { text: "طلای ۱۸ عیار"; Layout.fillWidth: true; font.pixelSize: 13 }
                    ValueText {
                        text: window.value("gold18", "—")
                        color: window.accent
                        font.pixelSize: 31
                        font.weight: Font.DemiBold
                        Layout.fillWidth: true
                    }
                    LabelText { text: "تومان  /  گرم"; Layout.fillWidth: true; font.pixelSize: 10 }
                    Canvas {
                        id: trendCanvas
                        Layout.columnSpan: 2
                        Layout.fillWidth: true
                        Layout.preferredHeight: 34
                        onWidthChanged: requestPaint()
                        onHeightChanged: requestPaint()
                        onPaint: {
                            const ctx = getContext("2d")
                            ctx.reset()
                            const points = marketController.goldTrend
                            if (!points || points.length < 2)
                                return
                            ctx.lineWidth = 2.1
                            ctx.strokeStyle = window.accent
                            ctx.beginPath()
                            for (let i = 0; i < points.length; ++i) {
                                const px = i * width / (points.length - 1)
                                const py = height - 4 - points[i] * (height - 8)
                                if (i === 0) ctx.moveTo(px, py)
                                else ctx.lineTo(px, py)
                            }
                            ctx.stroke()
                        }
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 9
                rowSpacing: 9
                visible: window.visibleItem("mesghal") || window.visibleItem("ounce")
                Layout.preferredHeight: visible ? (window.denseLayout ? 68 : 75) : 0

                MarketCard {
                    visible: window.visibleItem("mesghal")
                    label: "مثقال طلا"
                    marketValue: window.value("mesghal", "—")
                    changeData: window.changeValue("mesghalChange")
                    Layout.fillWidth: true
                }
                MarketCard {
                    visible: window.visibleItem("ounce")
                    label: "اونس جهانی"
                    marketValue: window.value("ounce", "—")
                    changeData: window.changeValue("ounceChange")
                    Layout.fillWidth: true
                }
            }

            SectionTitle {
                visible: window.visibleItem("coins")
                title: "بازار سکه"
                Layout.preferredHeight: visible ? (window.denseLayout ? 20 : 22) : 0
            }

            GridLayout {
                visible: window.visibleItem("coins")
                Layout.fillWidth: true
                Layout.preferredHeight: visible ? implicitHeight : 0
                columns: 2
                columnSpacing: 8
                rowSpacing: window.denseLayout ? 5 : 7

                CoinCard { visible: window.visibleItem("coinNim"); label: "نیم سکه"; marketValue: window.value("coinNim", "—"); changeData: window.changeValue("coinNimChange"); Layout.fillWidth: true }
                CoinCard { label: "سکه امامی"; marketValue: window.value("coin", "—"); changeData: window.changeValue("coinChange"); Layout.fillWidth: true; border.color: Qt.rgba(window.accent.r, window.accent.g, window.accent.b, 0.50) }
                CoinCard { visible: window.visibleItem("coinGhadim"); label: "سکه قدیم"; marketValue: window.value("coinGhadim", "—"); changeData: window.changeValue("coinGhadimChange"); Layout.fillWidth: true }
                CoinCard { visible: window.visibleItem("coinRob"); label: "ربع سکه"; marketValue: window.value("coinRob", "—"); changeData: window.changeValue("coinRobChange"); Layout.fillWidth: true }
                CoinCard { visible: window.visibleItem("coinParsian"); label: "پارسیان"; marketValue: window.value("coinParsian", "—"); changeData: window.changeValue("coinParsianChange"); Layout.fillWidth: true }
                CoinCard { visible: window.visibleItem("coinArzesh"); label: "ارزش ذاتی"; marketValue: window.value("coinArzesh", "—"); changeData: window.changeValue("coinArzeshChange"); Layout.fillWidth: true }
                CoinCard { visible: window.visibleItem("coinHobab"); label: "حباب سکه"; marketValue: window.value("coinHobab", "—"); changeData: window.changeValue("coinHobabChange"); Layout.fillWidth: true }
            }

            GlassCard {
                visible: window.visibleItem("dollar")
                Layout.fillWidth: true
                Layout.preferredHeight: visible ? (window.denseLayout ? 94 : 103) : 0
                border.color: "#4A37D7A0"
                color: "#C20D1B20"

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: window.denseLayout ? 10 : 13
                    Rectangle {
                        Layout.preferredWidth: 72; Layout.preferredHeight: 31; radius: 10
                        color: window.changeValue("dollarChange").positive ? "#1837D7A0" : "#20F06D78"
                        border.width: 1
                        border.color: window.changeValue("dollarChange").positive ? "#5037D7A0" : "#55F06D78"
                        Text {
                            anchors.centerIn: parent
                            text: window.changeValue("dollarChange").text
                            color: window.changeValue("dollarChange").positive ? window.emerald : window.danger
                            font.family: vazir.name
                            font.pixelSize: 11
                        }
                    }
                    Item { Layout.fillWidth: true }
                    ColumnLayout {
                        spacing: 1
                        LabelText { text: "دلار آمریکا"; Layout.alignment: Qt.AlignRight }
                        ValueText { text: window.value("dollar", "—"); font.pixelSize: 25; Layout.alignment: Qt.AlignRight }
                        LabelText {
                            text: "تومان  •  کمینه " + window.value("dollarLow", "—")
                                  + "  •  بیشینه " + window.value("dollarHigh", "—")
                            font.pixelSize: 9
                            Layout.alignment: Qt.AlignRight
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: 18
                LabelText { text: marketController.countdownText; font.pixelSize: 9 }
                Item { Layout.fillWidth: true }
                BusyIndicator {
                    visible: marketController.loading
                    running: visible
                    implicitWidth: 16
                    implicitHeight: 16
                    palette.accent: window.accent
                }
                LabelText {
                    text: marketController.stale ? "اطلاعات قبلی محفوظ است" : "دادهٔ زنده بازار"
                    color: marketController.stale ? window.accent : window.emerald
                    font.pixelSize: 9
                }
            }
        }
    }

    Popup {
        id: settingsPopup
        width: Math.min(420, window.width - 44)
        height: Math.min(570, window.height - 48)
        x: Math.round((window.width - width) / 2)
        y: Math.round((window.height - height) / 2)
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        padding: 18

        function themeIndex(key) {
            for (let i = 0; i < themeModel.count; ++i) {
                if (themeModel.get(i).keyName === key)
                    return i
            }
            return 0
        }

        function intervalIndex(seconds) {
            const values = [60, 300, 600, 900]
            const found = values.indexOf(seconds)
            return found >= 0 ? found : 1
        }

        function openWithValues() {
            const prefs = marketController.settings
            themeCombo.currentIndex = themeIndex(prefs.theme)
            intervalCombo.currentIndex = intervalIndex(prefs.refreshSeconds)
            const v = prefs.visibility || ({})
            gold18Toggle.checked = v.gold18 !== false
            mesghalToggle.checked = v.mesghal !== false
            ounceToggle.checked = v.ounce !== false
            coinsToggle.checked = v.coins !== false
            dollarToggle.checked = v.dollar !== false
            coinNimToggle.checked = v.coinNim !== false
            coinRobToggle.checked = v.coinRob !== false
            coinGhadimToggle.checked = v.coinGhadim !== false
            coinParsianToggle.checked = v.coinParsian !== false
            coinArzeshToggle.checked = v.coinArzesh !== false
            coinHobabToggle.checked = v.coinHobab !== false
            open()
        }

        Overlay.modal: Rectangle { color: "#A0000000" }
        background: Rectangle {
            radius: 21
            color: "#FC111720"
            border.width: 1
            border.color: "#58FFFFFF"
        }

        component StyledCombo: ComboBox {
            id: combo
            implicitHeight: 44
            font.family: vazir.name
            font.pixelSize: 12
            leftPadding: 36
            rightPadding: 13
            contentItem: Text {
                text: combo.displayText
                color: window.ink
                font: combo.font
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
            }
            indicator: Text {
                x: 12
                anchors.verticalCenter: parent.verticalCenter
                text: "⌄"
                color: window.muted
                font.pixelSize: 16
            }
            background: Rectangle {
                radius: 11
                color: combo.hovered ? "#20FFFFFF" : "#12FFFFFF"
                border.width: 1
                border.color: combo.activeFocus ? window.accent : window.hairline
            }
            popup: Popup {
                y: combo.height + 4
                width: combo.width
                implicitHeight: contentItem.implicitHeight + 12
                padding: 6
                contentItem: ListView {
                    clip: true
                    implicitHeight: contentHeight
                    model: combo.popup.visible ? combo.delegateModel : null
                    currentIndex: combo.highlightedIndex
                }
                background: Rectangle {
                    radius: 12
                    color: "#FF171D27"
                    border.width: 1
                    border.color: "#50FFFFFF"
                }
            }
        }

        component SettingToggle: CheckBox {
            id: toggle
            implicitHeight: 34
            spacing: 8
            font.family: vazir.name
            font.pixelSize: 11
            indicator: Rectangle {
                x: toggle.mirrored ? toggle.width - width - 9 : 9
                anchors.verticalCenter: parent.verticalCenter
                implicitWidth: 31
                implicitHeight: 18
                radius: 9
                color: toggle.checked ? window.accent : "#33404C5C"
                border.width: 1
                border.color: toggle.checked ? window.accent : "#55FFFFFF"
                Rectangle {
                    width: 12; height: 12; radius: 6
                    y: 3
                    x: toggle.checked ? parent.width - width - 3 : 3
                    color: toggle.checked ? "#0A0E14" : "#D9E0EA"
                    Behavior on x { NumberAnimation { duration: 120 } }
                }
            }
            contentItem: Text {
                leftPadding: toggle.mirrored ? 9 : toggle.indicator.width + toggle.spacing + 9
                rightPadding: toggle.mirrored ? toggle.indicator.width + toggle.spacing + 9 : 9
                text: toggle.text
                color: window.ink
                font: toggle.font
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                radius: 9
                color: toggle.hovered ? "#12FFFFFF" : "#08FFFFFF"
                border.width: 1
                border.color: "#18FFFFFF"
            }
        }

        contentItem: ColumnLayout {
            spacing: 9
            LayoutMirroring.enabled: true
            LayoutMirroring.childrenInherit: true

            RowLayout {
                Layout.fillWidth: true
                Text {
                    text: "تنظیمات ویجت"
                    color: window.ink
                    font.family: vazir.name
                    font.pixelSize: 18
                    Layout.fillWidth: true
                }
                IconButton { text: "×"; onClicked: settingsPopup.close() }
            }

            LabelText { text: "رنگ تم"; color: window.ink }
            StyledCombo {
                id: themeCombo
                Layout.fillWidth: true
                model: themeModel
                textRole: "name"
                delegate: ItemDelegate {
                    id: themeDelegate
                    required property int index
                    required property string name
                    required property string accentColor
                    width: themeCombo.width - 12
                    height: 38
                    highlighted: themeCombo.highlightedIndex === index
                    hoverEnabled: true
                    contentItem: Text {
                        text: themeDelegate.name
                        color: window.ink
                        font.family: vazir.name
                        font.pixelSize: 11
                        horizontalAlignment: Text.AlignRight
                        verticalAlignment: Text.AlignVCenter
                        rightPadding: 10
                    }
                    background: Rectangle {
                        radius: 8
                        color: themeDelegate.hovered || themeDelegate.highlighted ? "#22FFFFFF" : "transparent"
                        Rectangle {
                            anchors.left: parent.left
                            anchors.leftMargin: 5
                            anchors.verticalCenter: parent.verticalCenter
                            width: 4; height: 23; radius: 2
                            color: themeDelegate.accentColor
                            visible: themeDelegate.hovered || themeDelegate.highlighted
                        }
                    }
                }
            }

            LabelText { text: "فاصله بروزرسانی"; color: window.ink }
            StyledCombo {
                id: intervalCombo
                Layout.fillWidth: true
                model: ["۱ دقیقه", "۵ دقیقه", "۱۰ دقیقه", "۱۵ دقیقه"]
            }

            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#2AFFFFFF" }
            LabelText { text: "قیمت‌های قابل نمایش"; color: window.accent; font.pixelSize: 13 }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 10
                rowSpacing: 5
                SettingToggle { id: gold18Toggle; text: "طلای ۱۸ عیار"; Layout.fillWidth: true }
                SettingToggle { id: mesghalToggle; text: "مثقال"; Layout.fillWidth: true }
                SettingToggle { id: ounceToggle; text: "اونس جهانی"; Layout.fillWidth: true }
                SettingToggle { id: dollarToggle; text: "دلار"; Layout.fillWidth: true }
                SettingToggle { id: coinsToggle; text: "بازار سکه"; Layout.fillWidth: true }
                SettingToggle { id: coinNimToggle; text: "نیم سکه"; Layout.fillWidth: true }
                SettingToggle { id: coinRobToggle; text: "ربع سکه"; Layout.fillWidth: true }
                SettingToggle { id: coinGhadimToggle; text: "سکه قدیم"; Layout.fillWidth: true }
                SettingToggle { id: coinParsianToggle; text: "پارسیان"; Layout.fillWidth: true }
                SettingToggle { id: coinArzeshToggle; text: "ارزش ذاتی"; Layout.fillWidth: true }
                SettingToggle { id: coinHobabToggle; text: "حباب سکه"; Layout.fillWidth: true }
            }

            Item { Layout.fillHeight: true }

            RowLayout {
                Layout.fillWidth: true
                spacing: 9
                Button {
                    id: cancelButton
                    Layout.fillWidth: true
                    implicitHeight: 44
                    text: "انصراف"
                    font.family: vazir.name
                    contentItem: Text { text: cancelButton.text; color: window.ink; font: cancelButton.font; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    background: Rectangle { radius: 11; color: cancelButton.hovered ? "#24FFFFFF" : "#16FFFFFF"; border.width: 1; border.color: window.hairline }
                    onClicked: settingsPopup.close()
                }
                Button {
                    id: saveButton
                    Layout.fillWidth: true
                    implicitHeight: 44
                    text: "ذخیره"
                    font.family: vazir.name
                    contentItem: Text {
                        text: saveButton.text
                        color: "#080B10"
                        font.family: saveButton.font.family
                        font.pixelSize: saveButton.font.pixelSize
                        font.weight: Font.DemiBold
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle { radius: 11; color: saveButton.pressed ? Qt.darker(window.accent, 1.15) : window.accent }
                    onClicked: {
                        const intervals = [60, 300, 600, 900]
                        const selectedTheme = themeModel.get(themeCombo.currentIndex).keyName
                        marketController.saveSettings(selectedTheme, intervals[intervalCombo.currentIndex], {
                            gold18: gold18Toggle.checked,
                            mesghal: mesghalToggle.checked,
                            ounce: ounceToggle.checked,
                            coins: coinsToggle.checked,
                            dollar: dollarToggle.checked,
                            coinNim: coinNimToggle.checked,
                            coinRob: coinRobToggle.checked,
                            coinGhadim: coinGhadimToggle.checked,
                            coinParsian: coinParsianToggle.checked,
                            coinArzesh: coinArzeshToggle.checked,
                            coinHobab: coinHobabToggle.checked
                        })
                        settingsPopup.close()
                    }
                }
            }
        }
    }
}

