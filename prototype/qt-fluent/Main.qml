import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.FluentWinUI3

ApplicationWindow {
    id: window
    width: 520
    height: 820
    minimumWidth: 480
    minimumHeight: 760
    visible: true
    color: "transparent"
    flags: Qt.FramelessWindowHint | Qt.Window
    title: "J.A.R.V.I.S Gold — Qt Fluent Prototype"

    property color gold: "#F6B91F"
    property color goldSoft: "#DCA62A"
    property color emerald: "#37D7A0"
    property color danger: "#F06D78"
    property color ink: "#F4F6FA"
    property color muted: "#9099AA"
    property color panel: "#B8161B24"
    property color panelStrong: "#E51B202A"
    property color hairline: "#3BFFFFFF"
    palette.accent: gold
    palette.highlight: gold
    palette.highlightedText: "#0B0F16"

    FontLoader { id: vazir; source: "qrc:/fonts/vazirmatn-ui-regular.ttf" }

    ListModel {
        id: themeModel
        ListElement { name: "طلایی"; accent: "#F6B91F" }
        ListElement { name: "زمردی"; accent: "#2FD29A" }
        ListElement { name: "یاقوتی"; accent: "#EA5B70" }
        ListElement { name: "آبی اقیانوسی"; accent: "#3AA7FF" }
        ListElement { name: "بنفش نئونی"; accent: "#A970FF" }
        ListElement { name: "نقره‌ای"; accent: "#B8C2D1" }
        ListElement { name: "رزگلد"; accent: "#E6A1A7" }
    }

    component LabelText: Text {
        font.family: vazir.name
        font.pixelSize: 13
        color: window.muted
        horizontalAlignment: Text.AlignRight
        verticalAlignment: Text.AlignVCenter
        renderType: Text.NativeRendering
    }

    component ValueText: Text {
        font.family: vazir.name
        font.pixelSize: 20
        color: window.ink
        horizontalAlignment: Text.AlignRight
        verticalAlignment: Text.AlignVCenter
        renderType: Text.NativeRendering
    }

    component GlassCard: Rectangle {
        radius: 16
        color: window.panel
        border.width: 1
        border.color: window.hairline
    }

    component MarketCard: GlassCard {
        id: marketCard
        property string label: ""
        property string value: ""
        property string change: ""
        property bool positive: true
        implicitHeight: 75

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 13
            spacing: 5
            RowLayout {
                Layout.fillWidth: true
                LabelText { text: marketCard.label; Layout.fillWidth: true }
                Rectangle {
                    width: 6; height: 6; radius: 3
                    color: marketCard.positive ? window.emerald : window.danger
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Text {
                    text: marketCard.change
                    color: marketCard.positive ? window.emerald : window.danger
                    font.family: vazir.name; font.pixelSize: 11
                }
                ValueText {
                    text: marketCard.value
                    font.pixelSize: 17
                    Layout.fillWidth: true
                }
            }
        }
    }

    // Soft ambient layers visible through the translucent shell.
    Rectangle {
        width: 250; height: 250; radius: 125
        x: -80; y: -75
        color: "#1837D7A0"
    }
    Rectangle {
        width: 290; height: 290; radius: 145
        x: window.width - 200; y: 80
        color: "#1AF6B91F"
    }

    Rectangle {
        id: shell
        anchors.fill: parent
        anchors.margins: 10
        radius: 24
        color: "#F00B0F16"
        border.width: 1
        border.color: "#5AFFFFFF"
        clip: true

        gradient: Gradient {
            GradientStop { position: 0.0; color: "#F0131822" }
            GradientStop { position: 0.5; color: "#F00A0E15" }
            GradientStop { position: 1.0; color: "#F0070B11" }
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 18
            spacing: 12

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 55

                RowLayout {
                    anchors.fill: parent
                    spacing: 10

                    ToolButton {
                        text: "×"
                        font.pixelSize: 22
                        onClicked: window.close()
                        ToolTip.visible: hovered
                        ToolTip.text: "بستن"
                    }
                    ToolButton {
                        text: "⚙"
                        font.pixelSize: 18
                        onClicked: settings.open()
                        ToolTip.visible: hovered
                        ToolTip.text: "تنظیمات"
                    }
                    Item { Layout.fillWidth: true }
                    ColumnLayout {
                        spacing: 1
                        Layout.alignment: Qt.AlignRight
                        Text {
                            text: "J.A.R.V.I.S  GOLD"
                            color: window.ink
                            font.family: "Segoe UI Variable Display"
                            font.pixelSize: 18
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1.1
                        }
                        LabelText {
                            text: "آخرین بروزرسانی  •  ۰۷:۴۱"
                            font.pixelSize: 10
                            Layout.alignment: Qt.AlignRight
                        }
                    }
                    Item {
                        width: 48
                        height: 48

                        Image {
                            anchors.fill: parent
                            source: "qrc:/assets/jarvis-logo-transparent.png"
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            mipmap: true
                        }
                    }
                }

                DragHandler {
                    target: null
                    onActiveChanged: if (active) window.startSystemMove()
                }
            }

            RowLayout {
                Layout.fillWidth: true
                LabelText { text: "قیمت‌ها به تومان"; font.pixelSize: 11 }
                Item { Layout.fillWidth: true }
                Rectangle { width: 7; height: 7; radius: 4; color: window.emerald }
                Text {
                    text: "بازار آنلاین"
                    color: window.emerald
                    font.family: vazir.name; font.pixelSize: 12
                }
            }

            GlassCard {
                Layout.fillWidth: true
                Layout.preferredHeight: 178
                color: "#D0141923"
                border.color: "#8AF6B91F"

                Rectangle {
                    anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                    height: 4; radius: 2; color: window.gold
                    opacity: .72
                }

                GridLayout {
                    anchors.fill: parent
                    anchors.margins: 17
                    columns: 2
                    columnSpacing: 12
                    rowSpacing: 5

                    Rectangle {
                        Layout.rowSpan: 3
                        Layout.preferredWidth: 105
                        Layout.preferredHeight: 38
                        radius: 12
                        color: "#1937D7A0"
                        border.width: 1; border.color: "#5737D7A0"
                        Text {
                            anchors.centerIn: parent
                            text: "+۲٫۳۰٪  ↗"
                            color: window.emerald
                            font.family: vazir.name
                            font.pixelSize: 15
                        }
                    }
                    LabelText { text: "طلای ۱۸ عیار"; Layout.fillWidth: true; font.pixelSize: 14 }
                    ValueText {
                        text: "۲۶٬۲۷۷٬۰۲۵"
                        color: window.gold
                        font.pixelSize: 34
                        font.weight: Font.DemiBold
                        Layout.fillWidth: true
                    }
                    LabelText { text: "تومان  /  گرم"; Layout.fillWidth: true; font.pixelSize: 11 }
                    Item { Layout.columnSpan: 2; Layout.fillWidth: true; Layout.preferredHeight: 16 }
                    Canvas {
                        Layout.columnSpan: 2
                        Layout.fillWidth: true
                        Layout.preferredHeight: 35
                        onPaint: {
                            const c = getContext("2d")
                            c.reset(); c.lineWidth = 2.2; c.strokeStyle = window.gold
                            c.beginPath(); c.moveTo(0, 28); c.bezierCurveTo(55, 29, 78, 8, 130, 16)
                            c.bezierCurveTo(180, 24, 210, 2, 270, 8); c.bezierCurveTo(330, 15, 365, 3, width, 4)
                            c.stroke()
                        }
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 10
                rowSpacing: 10

                MarketCard { label: "مثقال طلا"; value: "۱۱۳٬۹۴۰٬۰۰۰"; change: "+۱٫۲٪"; Layout.fillWidth: true }
                MarketCard { label: "اونس جهانی"; value: "۳٬۶۵۴"; change: "+۰٫۴٪"; Layout.fillWidth: true }
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "بازار سکه"; color: window.gold; font.family: vazir.name; font.pixelSize: 15 }
                Rectangle { Layout.fillWidth: true; height: 1; color: "#28FFFFFF" }
                Rectangle { width: 5; height: 18; radius: 3; color: window.gold }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 10
                rowSpacing: 9

                MarketCard { label: "نیم سکه"; value: "۱۴۳٬۱۰۰٬۰۰۰"; change: "+۰٫۷٪"; Layout.fillWidth: true }
                MarketCard { label: "سکه امامی"; value: "۲۶۷٬۶۰۰٬۰۰۰"; change: "+۲٫۱٪"; Layout.fillWidth: true; border.color: "#70F6B91F" }
                MarketCard { label: "سکه قدیم"; value: "۲۶۰٬۵۰۰٬۰۰۰"; change: "+۰٫۴٪"; Layout.fillWidth: true }
                MarketCard { label: "ربع سکه"; value: "۷۶٬۸۰۰٬۰۰۰"; change: "−۰٫۲٪"; positive: false; Layout.fillWidth: true }
            }

            GlassCard {
                Layout.fillWidth: true
                Layout.preferredHeight: 103
                border.color: "#5537D7A0"
                color: "#B80D1C20"

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 15
                    Rectangle {
                        width: 70; height: 32; radius: 11
                        color: "#1937D7A0"; border.width: 1; border.color: "#5037D7A0"
                        Text { anchors.centerIn: parent; text: "+۱٫۶۴٪"; color: window.emerald; font.family: vazir.name; font.pixelSize: 12 }
                    }
                    Item { Layout.fillWidth: true }
                    ColumnLayout {
                        spacing: 3
                        LabelText { text: "دلار آمریکا"; Layout.alignment: Qt.AlignRight }
                        ValueText { text: "۲۹۷٬۷۰۰"; font.pixelSize: 28; Layout.alignment: Qt.AlignRight }
                        LabelText { text: "تومان   •   کمینه ۲۹۳٬۰۰۰"; font.pixelSize: 10; Layout.alignment: Qt.AlignRight }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 1
                LabelText { text: "بروزرسانی بعدی  ۰۴:۴۹"; font.pixelSize: 10 }
                Item { Layout.fillWidth: true }
                Rectangle { width: 6; height: 6; radius: 3; color: window.emerald }
                LabelText { text: "API متصل"; color: window.emerald; font.pixelSize: 10 }
            }
        }
    }

    Popup {
        id: settings
        width: 350
        height: 430
        x: Math.round((window.width - width) / 2)
        y: Math.round((window.height - height) / 2)
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        padding: 0

        Overlay.modal: Rectangle { color: "#8A000000" }
        background: Rectangle {
            radius: 20
            color: "#FA11161F"
            border.width: 1
            border.color: "#5AFFFFFF"
        }

        contentItem: ColumnLayout {
            anchors.margins: 20
            spacing: 14
            layoutDirection: Qt.RightToLeft

            RowLayout {
                Layout.fillWidth: true
                Text { text: "تنظیمات ویجت"; color: window.ink; font.family: vazir.name; font.pixelSize: 19; Layout.fillWidth: true }
                ToolButton { text: "×"; onClicked: settings.close() }
            }
            LabelText { text: "رنگ تم"; color: window.ink }
            ComboBox {
                id: themeCombo
                Layout.fillWidth: true
                model: themeModel
                textRole: "name"
                valueRole: "accent"
                currentIndex: 0
                font.family: vazir.name
                onActivated: window.gold = currentValue

                delegate: ItemDelegate {
                    id: themeOption
                    required property int index
                    required property string name
                    required property string accent
                    width: themeCombo.width
                    height: 42
                    highlighted: themeCombo.highlightedIndex === index
                    hoverEnabled: true

                    contentItem: Text {
                        text: themeOption.name
                        color: window.ink
                        font.family: vazir.name
                        font.pixelSize: 13
                        horizontalAlignment: Text.AlignRight
                        verticalAlignment: Text.AlignVCenter
                        rightPadding: 12
                    }

                    background: Rectangle {
                        radius: 7
                        color: themeOption.hovered || themeOption.highlighted
                               ? "#22FFFFFF" : "transparent"

                        Rectangle {
                            anchors.left: parent.left
                            anchors.leftMargin: 6
                            anchors.verticalCenter: parent.verticalCenter
                            width: 4
                            height: 24
                            radius: 2
                            color: themeOption.accent
                            visible: themeOption.hovered || themeOption.highlighted
                        }
                    }
                }
            }
            LabelText { text: "فاصله بروزرسانی"; color: window.ink }
            ComboBox {
                Layout.fillWidth: true
                model: ["۱ دقیقه", "۵ دقیقه", "۱۰ دقیقه", "۱۵ دقیقه"]
                currentIndex: 1
                font.family: vazir.name
            }
            Rectangle { Layout.fillWidth: true; height: 1; color: "#2AFFFFFF" }
            LabelText { text: "موارد قابل نمایش"; color: window.gold; font.pixelSize: 14 }
            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 18
                rowSpacing: 7
                Switch { text: "طلا"; checked: true; font.family: vazir.name }
                Switch { text: "ارز"; checked: true; font.family: vazir.name }
                Switch { text: "سکه"; checked: true; font.family: vazir.name }
                Switch { text: "اونس"; checked: true; font.family: vazir.name }
            }
            Item { Layout.fillHeight: true }
            Button {
                Layout.fillWidth: true
                text: "ذخیره تنظیمات"
                highlighted: true
                font.family: vazir.name
                onClicked: settings.close()
            }
        }
    }
}
