import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Layouts 1.15
import VoiceAI 1.0

ApplicationWindow {
    objectName: "mainWindow"
    visible: true
    width: 600
    height: 360

    ColumnLayout{
        anchors.fill: parent
        Button{
            Layout.preferredHeight: 30;
            Layout.preferredWidth: 100;
            text: qsTr("加载音频")
            font.pixelSize: 16
            background: Rectangle{
                color: "white"
            }
            onClicked: {
                for(var i = 0; i < 1; i++)
                {
                    repeater.itemAt(i).loadFile("16k.wav");
                }
            }
        }

        Repeater{
            id: repeater;
            model: 1
            SpectrogramItem{
                id: spect
                Layout.fillWidth: true;
                Layout.fillHeight: true;
            }
        }


    }
}
