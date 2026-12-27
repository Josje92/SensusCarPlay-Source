"""The app's icon: a play sign in an open ring, with a plus. Drawn here, no file of Apple's is used."""
from PySide6.QtCore import QPointF, QRectF, Qt
from PySide6.QtGui import QColor, QImage, QLinearGradient, QPainter, QPainterPath, QPen

# The part of the picture that is drawn on, as in Homebrew's icons (122 of 176, edges included). The rest is clear.
SHARE = 120/176


def draw(size):
    n = 1024
    image = QImage(n, n, QImage.Format_ARGB32_Premultiplied)
    image.fill(0)
    p = QPainter(image)
    p.setRenderHint(QPainter.Antialiasing)
    p.translate(n/2, n/2)
    p.scale(n*SHARE/100, n*SHARE/100)          # from here on the icon is -50 to 50
    ground = QLinearGradient(0, -50, 0, 50)
    ground.setColorAt(0, QColor('#5fe36f'))
    ground.setColorAt(1, QColor('#12b53c'))
    p.setPen(Qt.NoPen)
    p.setBrush(ground)
    p.drawRoundedRect(QRectF(-50, -50, 100, 100), 25, 25)
    # the ring, open where the plus is
    p.setBrush(Qt.NoBrush)
    p.setPen(QPen(QColor('white'), 8.5, Qt.SolidLine, Qt.RoundCap))
    p.drawArc(QRectF(-36, -36, 66, 66), 2*16, 266*16)
    play = QPainterPath(QPointF(-13, -18))
    play.lineTo(15, -3)
    play.lineTo(-13, 12)
    play.closeSubpath()
    p.setPen(QPen(QColor('white'), 5, Qt.SolidLine, Qt.RoundCap, Qt.RoundJoin))
    p.setBrush(QColor('white'))
    p.drawPath(play)
    p.setPen(QPen(QColor('white'), 10, Qt.SolidLine, Qt.RoundCap))
    p.drawLine(QPointF(27, 13), QPointF(27, 39))
    p.drawLine(QPointF(14, 26), QPointF(40, 26))
    p.end()
    # in halves, so that small sizes stay smooth
    while image.width() >= 2*size:
        image = image.scaled(image.width()//2, image.width()//2, Qt.IgnoreAspectRatio, Qt.SmoothTransformation)
    return image.scaled(size, size, Qt.IgnoreAspectRatio, Qt.SmoothTransformation).convertToFormat(QImage.Format_ARGB32)
