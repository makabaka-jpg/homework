import sys
from PyQt5.QtWidgets import QApplication, QDialog
from ui_main_window import Ui_Dialog


class MainWindow(QDialog, Ui_Dialog):
    def __init__(self):
        super().__init__()
        self.setupUi(self)


if __name__ == '__main__':
    app = QApplication(sys.argv)
    win = MainWindow()
    win.show()
    sys.exit(app.exec_())