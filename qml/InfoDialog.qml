pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Preview

Dialog {
    id: root

    required property PreviewController controller

    title: qsTr("Document Info")
    preferredWidth: 380

    ColumnLayout {
        width: parent.width
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Text {
                text: qsTr("File")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
                font.weight: Font.DemiBold
                color: Theme.textSecondary
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                elide: Text.ElideMiddle
                text: root.controller.fileName
                textFormat: Text.PlainText
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.textXs
                color: Theme.textPrimary
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Text {
                text: qsTr("Location")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
                font.weight: Font.DemiBold
                color: Theme.textSecondary
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                elide: Text.ElideMiddle
                text: root.controller.filePath
                textFormat: Text.PlainText
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.textXs
                color: Theme.textPrimary
            }
        }

        Divider { Layout.fillWidth: true }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Text {
                text: qsTr("Format")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
                font.weight: Font.DemiBold
                color: Theme.textSecondary
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                text: root.controller.formatLabel
                textFormat: Text.PlainText
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.textXs
                color: Theme.textPrimary
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Text {
                text: root.controller.isPdf ? qsTr("Pages") : qsTr("Dimensions")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
                font.weight: Font.DemiBold
                color: Theme.textSecondary
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                text: root.controller.dimensionsText
                textFormat: Text.PlainText
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.textXs
                color: Theme.textPrimary
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Text {
                text: qsTr("Size")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
                font.weight: Font.DemiBold
                color: Theme.textSecondary
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                text: root.controller.fileSizeText
                textFormat: Text.PlainText
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.textXs
                color: Theme.textPrimary
            }
        }

        RowLayout {
            visible: root.controller.isPdf && root.controller.pdfTitle !== ""
            Layout.fillWidth: true
            spacing: 12

            Text {
                text: qsTr("Title")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
                font.weight: Font.DemiBold
                color: Theme.textSecondary
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                elide: Text.ElideRight
                text: root.controller.pdfTitle
                textFormat: Text.PlainText
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
                color: Theme.textPrimary
            }
        }

        RowLayout {
            visible: root.controller.isPdf && root.controller.pdfAuthor !== ""
            Layout.fillWidth: true
            spacing: 12

            Text {
                text: qsTr("Author")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
                font.weight: Font.DemiBold
                color: Theme.textSecondary
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                elide: Text.ElideRight
                text: root.controller.pdfAuthor
                textFormat: Text.PlainText
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
                color: Theme.textPrimary
            }
        }
    }

    footer: Row {
        spacing: Theme.sp2

        Button {
            text: qsTr("Close")
            variant: Button.Variant.Filled
            size: Button.Size.Sm
            onClicked: root.close()
        }
    }
}
