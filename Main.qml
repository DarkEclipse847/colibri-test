import QtQuick
import QtQuick.Controls

Window {
    width: 550
    height: 600
    visible: true
    title: qsTr("XOR File Processor (10GB+ Ready)")

    //в QT6 должен работать этот тэг, но QT-Creator ругается, почему?
    //onClosing: {
    //    fileProcessor.shutdown();
    //}

    Column {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12
        Label { text: "Путь к исходным файлам:" ; font.bold: true }
        TextField { id: txtSourceDir; width: parent.width; text: "C:/SourceFolder" }
        Label { text: "Путь сохранения результатов:" ; font.bold: true }
        TextField { id: txtTargetDir; width: parent.width; text: "C:/TargetFolder" }
        Label { text: "Маска файлов *.txt или *.bin:" ; font.bold: true }
        TextField { id: txtMask; width: parent.width; text: "*.txt" }
        Label { text: "HEX Значение операции XOR (8 байт/16 символов):" ; font.bold: true }
        TextField { id: txtHexKey; width: parent.width; text: "1234567890abcdef"; maximumLength: 16 }
        Row {
            spacing: 20
            CheckBox { id: chkDeleteSource; text: "Удалять входные файлы" }
            CheckBox { id: chkOverwrite; text: "Перезаписывать при дублировании имени"; checked: false }
        }
        GroupBox {
            title: "Режим запуска"
            width: parent.width
            Row {
                spacing: 15
                RadioButton { id: rbSingleRun; text: "Разовый запуск"; checked: true }
                RadioButton { id: rbTimerRun; text: "По таймеру" }

                Label { text: "Интервал (мс):"; anchors.verticalCenter: parent.verticalCenter; enabled: rbTimerRun.checked }
                SpinBox { id: sbInterval; from: 500; to: 60000; value: 2000; enabled: rbTimerRun.checked }
            }
        }
        GroupBox {
            title: "Статус выполнения"
            width: parent.width
            Column {
                width: parent.width
                spacing: 5
                Text {
                    text: fileProcessor.status
                    width: parent.width
                    wrapMode: Text.Wrap
                    font.pixelSize: 13
                    color: "#333333"
                }
                ProgressBar {
                    id: pBar
                    width: parent.width
                    value: fileProcessor.progress / 100.0
                }
            }
        }
        Row {
            spacing: 10
            anchors.horizontalCenter: parent.horizontalCenter

            Button {
                text: "Запустить"
                enabled: !fileProcessor.isProcessing
                onClicked: {
                    fileProcessor.start(
                        txtSourceDir.text, txtTargetDir.text, txtMask.text,
                        chkDeleteSource.checked, chkOverwrite.checked, txtHexKey.text,
                        rbTimerRun.checked, sbInterval.value
                    );
                }
            }

            Button {
                text: "Пауза"
                enabled: fileProcessor.isProcessing
                onClicked: fileProcessor.pause()
            }

            Button {
                text: "Продолжить"
                enabled: fileProcessor.isProcessing
                onClicked: fileProcessor.resume()
            }

            Button {
                text: "Стоп"
                onClicked: fileProcessor.stop()
            }
        }
    }
}
