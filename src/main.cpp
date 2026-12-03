#include <QApplication>
#include <QMainWindow>
#include <QPdfDocument>
#include <QPdfView>
#include <QPdfPageNavigator>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPathItem>
#include <QSplitter>
#include <QToolBar>
#include <QToolButton>
#include <QPushButton>
#include <QFileDialog>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QColorDialog>
#include <QSpinBox>
#include <QStatusBar>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QScrollBar>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTimer>
#include <QCryptographicHash>
#include <QLocalServer>
#include <QLocalSocket>
#include <QCommandLineParser>
#include <QDesktopServices>
#include <QPainter>
#include <QPainterPathStroker>
#include <QLineF>
#include <QButtonGroup>
#include <QHash>
#include <QFrame>
#include <QStyle>
#include <QShortcut>
#include <QCloseEvent>
#include <QFont>
#include <functional>
#include <cmath>

struct Destination {
    int page = 0;
    qreal zoom = 0;
    QPointF point;
    bool hasPage = false, hasZoom = false, hasPoint = false;
};

static Destination parseDestination(const QUrl &url) {
    Destination d;
    const auto parts = url.fragment(QUrl::FullyDecoded).split('&', Qt::SkipEmptyParts);
    for (const auto &part : parts) {
        const int eq = part.indexOf('=');
        if (eq < 0) continue;
        const auto key = part.left(eq).toLower();
        const auto value = part.mid(eq + 1);
        if (key == "page") {
            bool ok = false;
            const int p = value.toInt(&ok);
            if (ok && p > 0) { d.page = p - 1; d.hasPage = true; }
        } else if (key == "zoom") {
            const auto values = value.split(',');
            bool ok = false;
            const double z = values.value(0).toDouble(&ok);
            if (ok && z > 0) { d.zoom = z / 100.0; d.hasZoom = true; }
            if (values.size() >= 3) {
                bool xok = false, yok = false;
                const double x = values[1].toDouble(&xok);
                const double y = values[2].toDouble(&yok);
                if (xok && yok) { d.point = QPointF(x * .75, y * .75); d.hasPoint = true; }
            }
        }
    }
    return d;
}

static bool isPdfUrl(const QUrl &url) {
    return url.path().endsWith(".pdf", Qt::CaseInsensitive);
}

static QIcon glyphIcon(int kind, QColor color = QColor("#45454b")) {
    QPixmap pix(64, 64);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    QPen pen(color, 4.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    if (kind == 0) { // open
        QPainterPath a; a.moveTo(8, 20); a.lineTo(27, 20); a.lineTo(33, 27); a.lineTo(56, 27); a.lineTo(51, 49); a.lineTo(10, 49); a.closeSubpath(); p.drawPath(a);
        p.drawLine(8, 20, 8, 43);
    } else if (kind == 1) { // undo
        QPainterPath a; a.moveTo(23, 17); a.lineTo(9, 29); a.lineTo(23, 41); p.drawPath(a);
        p.drawArc(17, 18, 39, 31, 25 * 16, 235 * 16);
    } else if (kind == 2) { // save
        p.drawRoundedRect(11, 9, 42, 46, 5, 5);
        p.drawRect(20, 10, 24, 16);
        p.drawRoundedRect(20, 34, 24, 16, 2, 2);
    } else if (kind == 3) { // pen
        QPainterPath a; a.moveTo(17, 47); a.lineTo(22, 33); a.lineTo(43, 12); a.lineTo(53, 22); a.lineTo(32, 43); a.closeSubpath(); p.drawPath(a); p.drawLine(22, 33, 32, 43);
    } else if (kind == 4) { // eraser
        QPainterPath a; a.moveTo(11, 38); a.lineTo(35, 13); a.lineTo(54, 32); a.lineTo(34, 52); a.lineTo(22, 52); a.closeSubpath(); p.drawPath(a); p.drawLine(25, 24, 44, 43);
    } else if (kind == 5) { // palette
        p.drawEllipse(QPointF(31, 32), 22, 22);
        p.setBrush(color); p.drawEllipse(QPointF(23, 23), 4, 4); p.drawEllipse(QPointF(38, 19), 4, 4); p.drawEllipse(QPointF(45, 34), 4, 4);
    } else if (kind == 6) {
        p.drawLine(11, 32, 53, 32);
    } else if (kind == 7) {
        p.setPen(QPen(color, 9, Qt::SolidLine, Qt::RoundCap)); p.drawLine(11, 32, 53, 32);
    } else if (kind == 8) { // fit
        p.drawLine(12, 24, 12, 12); p.drawLine(12, 12, 24, 12);
        p.drawLine(40, 12, 52, 12); p.drawLine(52, 12, 52, 24);
        p.drawLine(12, 40, 12, 52); p.drawLine(12, 52, 24, 52);
        p.drawLine(40, 52, 52, 52); p.drawLine(52, 52, 52, 40);
    }
    return QIcon(pix);
}

class InfiniteCanvas final : public QGraphicsView {
    Q_OBJECT
public:
    explicit InfiniteCanvas(QWidget *parent = nullptr) : QGraphicsView(parent) {
        auto *s = new QGraphicsScene(this);
        s->setSceneRect(-100000, -100000, 200000, 200000);
        setScene(s);
        setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        setTransformationAnchor(AnchorUnderMouse);
        setResizeAnchor(AnchorViewCenter);
        setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
        setCacheMode(QGraphicsView::CacheNone);
        setFrameShape(QFrame::NoFrame);
        setBackgroundBrush(QColor("#f5f5f7"));
        setDragMode(QGraphicsView::NoDrag);
        setMouseTracking(true);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        setStyleSheet("QScrollBar:vertical{background:transparent;width:8px;margin:0;border:0}QScrollBar::handle:vertical{background:#c7c7ce;border-radius:4px;min-height:28px}QScrollBar:horizontal{background:transparent;height:8px;margin:0;border:0}QScrollBar::handle:horizontal{background:#c7c7ce;border-radius:4px;min-width:28px}");
    }

    void setColour(const QColor &c) { colour = c; eraser = false; emit toolChanged(false); }
    void setWidth(qreal w) { strokeWidth = w; }
    void setEraser(bool enabled) { eraser = enabled; emit toolChanged(enabled); }
    QColor currentColour() const { return colour; }
    bool isEraser() const { return eraser; }

    QJsonArray data() const {
        QJsonArray result;
        for (auto *item : strokes) {
            QJsonObject obj;
            QJsonArray points;
            const auto samples = strokeSamples.value(item);
            for (const auto &sample : samples)
                points.append(QJsonArray{sample.x(), sample.y()});
            obj["points"] = points;
            obj["colour"] = item->pen().color().name(QColor::HexArgb);
            obj["width"] = item->pen().widthF();
            result.append(obj);
        }
        return result;
    }

    void restore(const QJsonArray &array) {
        clear();
        for (const auto &value : array) {
            const auto obj = value.toObject();
            const auto points = obj["points"].toArray();
            if (points.isEmpty()) continue;
            QVector<QPointF> samples;
            for (const auto &pointValue : points) {
                const auto pair = pointValue.toArray();
                if (pair.size() != 2) continue;
                samples.append(QPointF(pair[0].toDouble(), pair[1].toDouble()));
            }
            if (samples.isEmpty()) continue;
            auto *item = scene()->addPath(smoothPath(samples), QPen(QColor(obj["colour"].toString()),
                obj["width"].toDouble(3), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            strokes.append(item);
            strokeSamples.insert(item, samples);
        }
        viewport()->update();
    }

    void clear() {
        for (auto *item : strokes) { scene()->removeItem(item); delete item; }
        strokes.clear();
        strokeSamples.clear();
        viewport()->update();
    }

    void undo() {
        if (strokes.isEmpty()) return;
        auto *item = strokes.takeLast();
        strokeSamples.remove(item);
        scene()->removeItem(item);
        delete item;
        emit changed();
        viewport()->update();
    }

signals:
    void changed();
    void toolChanged(bool eraser);

protected:
    void drawBackground(QPainter *painter, const QRectF &rect) override {
        painter->fillRect(rect, QColor("#f5f5f7"));
    }

    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::MiddleButton ||
            (event->button() == Qt::LeftButton && (event->modifiers() & Qt::AltModifier))) {
            panning = true;
            lastPan = event->pos();
            viewport()->setCursor(Qt::ClosedHandCursor);
            event->accept();
            return;
        }
        if (event->button() == Qt::LeftButton) {
            const QPointF point = mapToScene(event->pos());
            if (eraser) { eraseAt(point); event->accept(); return; }
            points.clear();
            points.append(point);
            active = scene()->addPath(QPainterPath(point),
                QPen(colour, strokeWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            strokes.append(active);
            strokeSamples.insert(active, points);
            event->accept();
            return;
        }
        QGraphicsView::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if (panning) {
            const QPoint delta = event->pos() - lastPan;
            lastPan = event->pos();
            horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
            verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
            event->accept();
            return;
        }
        if (active && (event->buttons() & Qt::LeftButton)) {
            const QPointF point = mapToScene(event->pos());
            if (points.isEmpty() || QLineF(points.last(), point).length() >= 0.65) {
                points.append(point);
                strokeSamples[active] = points;
                active->setPath(smoothPath(points));
            }
            event->accept();
            return;
        }
        if (eraser && (event->buttons() & Qt::LeftButton)) {
            eraseAt(mapToScene(event->pos()));
            event->accept();
            return;
        }
        QGraphicsView::mouseMoveEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        if (panning) {
            panning = false;
            viewport()->unsetCursor();
            event->accept();
            return;
        }
        if (event->button() == Qt::LeftButton && active) {
            active->setPath(smoothPath(points));
            strokeSamples[active] = points;
            active = nullptr;
            points.clear();
            emit changed();
            event->accept();
            return;
        }
        QGraphicsView::mouseReleaseEvent(event);
    }

    void wheelEvent(QWheelEvent *event) override {
        if (event->modifiers() & Qt::ControlModifier) {
            const qreal factor = event->angleDelta().y() > 0 ? 1.12 : 1.0 / 1.12;
            scale(factor, factor);
            event->accept();
            return;
        }
        QGraphicsView::wheelEvent(event);
    }

private:
    QPainterPath smoothPath(const QVector<QPointF> &pts) const {
        QPainterPath path;
        if (pts.isEmpty()) return path;
        path.moveTo(pts.first());
        if (pts.size() == 1) {
            path.lineTo(pts.first() + QPointF(0.01, 0.01));
            return path;
        }
        if (pts.size() == 2) {
            path.lineTo(pts.last());
            return path;
        }
        for (int i = 1; i < pts.size() - 1; ++i) {
            const QPointF mid = (pts[i] + pts[i + 1]) / 2.0;
            path.quadTo(pts[i], mid);
        }
        path.lineTo(pts.last());
        return path;
    }

    void eraseAt(const QPointF &point) {
        QPainterPath eraserPath;
        eraserPath.addEllipse(point, 13.0, 13.0);
        const auto candidates = scene()->items(eraserPath.boundingRect());
        bool removed = false;
        for (auto *graphicsItem : candidates) {
            auto *pathItem = qgraphicsitem_cast<QGraphicsPathItem *>(graphicsItem);
            if (!pathItem || pathItem == active) continue;
            QPainterPathStroker stroker;
            stroker.setWidth(qMax<qreal>(pathItem->pen().widthF(), 2.0) + 22.0);
            const auto expanded = stroker.createStroke(pathItem->path());
            if (expanded.intersects(eraserPath)) {
                strokes.removeAll(pathItem);
                strokeSamples.remove(pathItem);
                scene()->removeItem(pathItem);
                delete pathItem;
                removed = true;
            }
        }
        if (removed) emit changed();
        viewport()->update();
    }

    QColor colour = QColor("#0a65d8");
    qreal strokeWidth = 3.2;
    bool eraser = false;
    bool panning = false;
    QPoint lastPan;
    QVector<QPointF> points;
    QGraphicsPathItem *active = nullptr;
    QList<QGraphicsPathItem *> strokes;
    QHash<QGraphicsPathItem *, QVector<QPointF>> strokeSamples;
};

class Window final : public QMainWindow {
public:
    Window() {
        setWindowTitle("Pinpoint");
        resize(1500, 920);
        setMinimumSize(980, 620);
        setStyleSheet(R"(
            QMainWindow,QWidget#root{background:#f5f5f7;color:#1d1d1f;font-family:"SF Pro Display","Inter","Noto Sans",sans-serif;font-size:13px}
            QToolBar{background:#fbfbfd;border:0;border-bottom:1px solid #dedee3;spacing:5px;padding:7px 13px}
            QToolButton{color:#424248;background:transparent;border:1px solid transparent;border-radius:8px;padding:6px}
            QToolButton:hover{background:#e9e9ee;border-color:#e1e1e6}
            QToolButton:checked{background:#e3edff;border:1px solid #b9d0ff;color:#075bd8}
            QSplitter::handle{background:#e2e2e7;width:1px}
            QStatusBar{background:#f5f5f7;color:#77777f;border:0;border-top:1px solid #e5e5ea;padding:3px 10px}
            QLabel#brand{color:#1d1d1f;font-size:16px;font-weight:700;padding:0 16px 0 5px;letter-spacing:-.35px}
            QLabel#panelTitle{color:#77777f;font-size:10px;font-weight:700;letter-spacing:.8px;padding-left:14px}
            QLabel#documentName{color:#29292e;font-size:12px;font-weight:600;padding-left:10px}
            QSpinBox{background:#ffffff;color:#29292e;border:1px solid #dedee3;border-radius:7px;padding:6px 9px;min-width:88px;selection-background-color:#0a65d8}
            QSpinBox:focus{border:1px solid #78aaf4}
            QPdfView{background:#f5f5f7;border:0}
            QFrame#palette{background:rgba(255,255,255,245);border:1px solid #dedee3;border-radius:13px}
            QToolButton#paletteTool{color:#45454b;background:transparent;border:0;border-radius:8px;padding:6px}
            QToolButton#paletteTool:hover{background:#ededf1}
            QPushButton#swatch{border:2px solid #fff;border-radius:12px;min-width:24px;max-width:24px;min-height:24px;max-height:24px}
            QPushButton#swatch:checked{border:3px solid #0a65d8}
            QToolTip{background:#252529;color:#fff;border:0;padding:5px 8px;border-radius:5px}
        )");
        doc = new QPdfDocument(this);
        build();
        saveTimer.setSingleShot(true);
        saveTimer.setInterval(650);
        connect(&saveTimer, &QTimer::timeout, this, [this] { save(); });
        connect(canvas, &InfiniteCanvas::changed, this, [this] {
            if (!pdfPath.isEmpty()) saveTimer.start();
        });
    }

    void openArg(const QString &arg) {
        const QUrl url(arg);
        if ((url.scheme() == "http" || url.scheme() == "https") && url.isValid()) {
            if (isPdfUrl(url)) { pending = parseDestination(url); hasPending = true; download(url); }
            else QDesktopServices::openUrl(url);
            return;
        }
        if (QFileInfo::exists(arg)) openPdf(arg);
    }

private:
    QToolButton *iconButton(QToolBar *bar, int iconKind, const QString &tip,
                            const std::function<void()> &action, bool checkable = false) {
        auto *button = new QToolButton;
        button->setIcon(glyphIcon(iconKind));
        button->setIconSize(QSize(21, 21));
        button->setToolButtonStyle(Qt::ToolButtonIconOnly);
        button->setAutoRaise(true);
        button->setCheckable(checkable);
        button->setToolTip(tip);
        button->setAccessibleName(tip);
        button->setFixedSize(38, 36);
        bar->addWidget(button);
        connect(button, &QToolButton::clicked, this, [action] { action(); });
        return button;
    }

    QWidget *panelHeader(const QString &title) {
        auto *header = new QWidget;
        header->setFixedHeight(48);
        auto *layout = new QHBoxLayout(header);
        layout->setContentsMargins(0, 0, 10, 0);
        layout->setSpacing(8);
        auto *label = new QLabel(title);
        label->setObjectName("panelTitle");
        layout->addWidget(label);
        layout->addStretch();
        return header;
    }

    void build() {
        auto *root = new QWidget;
        root->setObjectName("root");
        auto *outer = new QVBoxLayout(root);
        outer->setContentsMargins(0, 0, 0, 0);
        outer->setSpacing(0);

        auto *mainBar = new QToolBar;
        mainBar->setMovable(false);
        mainBar->setIconSize(QSize(21, 21));
        auto *brand = new QLabel("Pinpoint");
        brand->setObjectName("brand");
        mainBar->addWidget(brand);
        mainBar->addSeparator();
        iconButton(mainBar, 0, "Open PDF", [this] {
            const auto file = QFileDialog::getOpenFileName(this, "Open PDF", {}, "PDF documents (*.pdf)");
            if (!file.isEmpty()) openPdf(file);
        });
        iconButton(mainBar, 1, "Undo last stroke", [this] { canvas->undo(); });
        iconButton(mainBar, 2, "Save workspace", [this] { save(); });
        outer->addWidget(mainBar);

        auto *split = new QSplitter(Qt::Horizontal);
        split->setHandleWidth(5);
        split->setChildrenCollapsible(false);

        auto *left = new QWidget;
        left->setMinimumWidth(330);
        auto *leftLayout = new QVBoxLayout(left);
        leftLayout->setContentsMargins(0, 0, 0, 0);
        leftLayout->setSpacing(0);
        auto *pdfHeader = panelHeader("PDF DOCUMENT");
        auto *pdfHeaderLayout = qobject_cast<QHBoxLayout *>(pdfHeader->layout());
        documentName = new QLabel("No document open");
        documentName->setObjectName("documentName");
        pdfHeaderLayout->insertWidget(1, documentName);
        page = new QSpinBox;
        page->setPrefix("Page ");
        page->setMinimum(1);
        page->setMaximum(1);
        pdfHeaderLayout->addWidget(page);
        leftLayout->addWidget(pdfHeader);
        view = new QPdfView;
        view->setDocument(doc);
        view->setPageMode(QPdfView::PageMode::MultiPage);
        view->setZoomMode(QPdfView::ZoomMode::FitToWidth);
        view->setStyleSheet("QPdfView{background:#202733;border:0}");
        leftLayout->addWidget(view, 1);
        connect(page, qOverload<int>(&QSpinBox::valueChanged), this, [this](int value) {
            view->pageNavigator()->jump(value - 1, QPointF(), 0);
        });
        connect(doc, &QPdfDocument::pageCountChanged, this, [this](int count) {
            page->setMaximum(qMax(1, count));
        });
        connect(view->pageNavigator(), &QPdfPageNavigator::currentPageChanged, this, [this](int current) {
            page->blockSignals(true);
            page->setValue(current + 1);
            page->blockSignals(false);
            if (!pdfPath.isEmpty()) saveTimer.start();
        });

        auto *right = new QWidget;
        right->setMinimumWidth(360);
        auto *rightLayout = new QVBoxLayout(right);
        rightLayout->setContentsMargins(0, 0, 0, 0);
        rightLayout->setSpacing(0);
        auto *canvasHeader = new QWidget;
        canvasHeader->setFixedHeight(54);
        auto *tools = new QToolBar;
        tools->setMovable(false);
        tools->setIconSize(QSize(21, 21));
        tools->addWidget([] {
            auto *label = new QLabel("ANNOTATIONS");
            label->setObjectName("panelTitle");
            return label;
        }());
        tools->addSeparator();
        auto *pen = iconButton(tools, 3, "Pen", [this] { canvas->setEraser(false); }, true);
        auto *eraser = iconButton(tools, 4, "Eraser", [this] { canvas->setEraser(true); }, true);
        auto *toolGroup = new QButtonGroup(this);
        toolGroup->setExclusive(true);
        toolGroup->addButton(pen);
        toolGroup->addButton(eraser);
        pen->setChecked(true);
        iconButton(tools, 5, "Choose pen colour", [this] {
            const auto chosen = QColorDialog::getColor(canvas->currentColour(), this, "Pen colour");
            if (chosen.isValid()) canvas->setColour(chosen);
        });
        tools->addSeparator();
        iconButton(tools, 6, "Fine stroke", [this] { canvas->setWidth(2.0); });
        iconButton(tools, 7, "Bold stroke", [this] { canvas->setWidth(5.0); });
        iconButton(tools, 8, "Reset canvas zoom", [this] { canvas->resetTransform(); });
        canvasHeader->setLayout(new QHBoxLayout);
        canvasHeader->layout()->setContentsMargins(0, 0, 8, 0);
        canvasHeader->layout()->addWidget(tools);
        rightLayout->addWidget(canvasHeader);
        auto *canvasWorkspace = new QWidget;
        auto *workspaceStack = new QGridLayout(canvasWorkspace);
        workspaceStack->setContentsMargins(0, 0, 0, 0);
        canvas = new InfiniteCanvas(canvasWorkspace);
        workspaceStack->addWidget(canvas, 0, 0);

        auto *paletteRow = new QWidget;
        auto *paletteOuter = new QHBoxLayout(paletteRow);
        paletteOuter->setContentsMargins(0, 0, 0, 14);
        paletteOuter->addStretch();
        auto *palette = new QFrame;
        palette->setObjectName("palette");
        palette->setFixedHeight(58);
        auto *paletteLayout = new QHBoxLayout(palette);
        paletteLayout->setContentsMargins(12, 5, 12, 5);
        paletteLayout->setSpacing(7);
        auto addPaletteTool = [this, paletteLayout](int kind, const QString &tip, std::function<void()> action) {
            auto *button = new QToolButton;
            button->setObjectName("paletteTool");
            button->setIcon(glyphIcon(kind, QColor("#66666d")));
            button->setIconSize(QSize(20,20));
            button->setFixedSize(34,36);
            button->setToolTip(tip);
            paletteLayout->addWidget(button);
            connect(button, &QToolButton::clicked, this, [action] { action(); });
        };
        addPaletteTool(1, "Undo", [this] { canvas->undo(); });
        auto *separator1 = new QFrame;
        separator1->setFrameShape(QFrame::VLine);
        separator1->setStyleSheet("color:#e7e1d8");
        paletteLayout->addWidget(separator1);
        addPaletteTool(3, "Pen", [this, pen] { canvas->setEraser(false); pen->setChecked(true); });
        addPaletteTool(4, "Eraser", [this, eraser] { canvas->setEraser(true); eraser->setChecked(true); });
        addPaletteTool(6, "Fine line", [this] { canvas->setWidth(1.8); });
        addPaletteTool(7, "Bold line", [this] { canvas->setWidth(4.2); });
        auto *separator2 = new QFrame;
        separator2->setFrameShape(QFrame::VLine);
        separator2->setStyleSheet("color:#e7e1d8");
        paletteLayout->addWidget(separator2);
        const QList<QColor> swatches = {QColor("#0a65d8"), QColor("#30343b"), QColor("#737982"),
            QColor("#a9adb3"), QColor("#d5d4cf"), QColor("#e9e7e1"), QColor("#d65b4b"),
            QColor("#e49a32"), QColor("#4b9a72"), QColor("#5489c7")};
        for (const auto &swatch : swatches) {
            auto *chip = new QPushButton;
            chip->setObjectName("swatch");
            chip->setCheckable(true);
            chip->setChecked(swatch == canvas->currentColour());
            chip->setStyleSheet(QString("QPushButton#swatch{background:%1}").arg(swatch.name()));
            chip->setToolTip(swatch.name());
            paletteLayout->addWidget(chip);
            connect(chip, &QPushButton::clicked, this, [this, swatch, palette, chip] {
                canvas->setColour(swatch);
                for (auto *other : palette->findChildren<QPushButton*>("swatch"))
                    other->setChecked(other == chip);
            });
        }
        paletteOuter->addWidget(palette);
        paletteOuter->addStretch();
        workspaceStack->addWidget(paletteRow, 0, 0, Qt::AlignHCenter | Qt::AlignBottom);
        rightLayout->addWidget(canvasWorkspace, 1);

        connect(canvas, &InfiniteCanvas::toolChanged, this, [pen, eraser](bool isEraser) {
            pen->setChecked(!isEraser);
            eraser->setChecked(isEraser);
        });

        split->addWidget(left);
        split->addWidget(right);
        split->setStretchFactor(0, 44);
        split->setStretchFactor(1, 56);
        split->setSizes({650, 850});
        outer->addWidget(split, 1);
        setCentralWidget(root);
        auto *openShortcut = new QShortcut(QKeySequence::Open, this);
        connect(openShortcut, &QShortcut::activated, this, [this] {
            const auto file = QFileDialog::getOpenFileName(this, "Open PDF", {}, "PDF documents (*.pdf)");
            if (!file.isEmpty()) openPdf(file);
        });
        auto *saveShortcut = new QShortcut(QKeySequence::Save, this);
        connect(saveShortcut, &QShortcut::activated, this, [this] { save(); });
        auto *undoShortcut = new QShortcut(QKeySequence::Undo, this);
        connect(undoShortcut, &QShortcut::activated, canvas, &InfiniteCanvas::undo);
        statusBar()->hide();
    }

    void closeEvent(QCloseEvent *event) override {
        save();
        QMainWindow::closeEvent(event);
    }

    QString workspacePath() const {
        const auto directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/workspaces";
        QDir().mkpath(directory);
        const auto hash = QCryptographicHash::hash(pdfPath.toUtf8(), QCryptographicHash::Sha256).toHex();
        return directory + "/" + hash + ".json";
    }

    void save() {
        if (pdfPath.isEmpty()) return;
        QJsonObject object;
        object["pdf"] = pdfPath;
        object["strokes"] = canvas->data();
        object["page"] = view->pageNavigator()->currentPage();
        object["zoom"] = view->zoomFactor();
        QSaveFile file(workspacePath());
        if (file.open(QIODevice::WriteOnly)) {
            file.write(QJsonDocument(object).toJson(QJsonDocument::Compact));
            if (file.commit())
                statusBar()->showMessage("Workspace saved", 1800);
            else
                statusBar()->showMessage("Could not save workspace: " + file.errorString(), 3500);
        }
    }

    void restore() {
        QFile file(workspacePath());
        if (!file.open(QIODevice::ReadOnly)) { canvas->clear(); return; }
        const auto object = QJsonDocument::fromJson(file.readAll()).object();
        canvas->restore(object["strokes"].toArray());
        const int savedPage = object["page"].toInt();
        if (savedPage >= 0 && savedPage < doc->pageCount())
            view->pageNavigator()->jump(savedPage, QPointF(), object["zoom"].toDouble());
    }

    void openPdf(const QString &filePath) {
        if (!pdfPath.isEmpty()) save();
        doc->close();
        if (doc->load(filePath) != QPdfDocument::Error::None) {
            statusBar()->showMessage("Could not open this PDF");
            return;
        }
        pdfPath = filePath;
        setWindowTitle("Pinpoint  ·  " + QFileInfo(filePath).fileName());
        documentName->setText(QFileInfo(filePath).fileName());
        restore();
        if (hasPending) {
            const int targetPage = qBound(0, pending.page, qMax(0, doc->pageCount() - 1));
            const qreal targetZoom = pending.hasZoom ? pending.zoom * 1.333333 : 0;
            view->pageNavigator()->jump(targetPage, pending.hasPoint ? pending.point : QPointF(), targetZoom);
            hasPending = false;
        }
    }

    void download(const QUrl &url) {
        statusBar()->showMessage("Downloading linked PDF…");
        QNetworkRequest request(url);
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        auto *reply = network.get(request);
        connect(reply, &QNetworkReply::finished, this, [this, reply, url] {
            const auto bytes = reply->readAll();
            if (reply->error() != QNetworkReply::NoError) {
                statusBar()->showMessage("Download failed: " + reply->errorString());
                reply->deleteLater();
                return;
            }
            const auto directory = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/pdf";
            QDir().mkpath(directory);
            auto filename = QFileInfo(url.path()).fileName();
            if (filename.isEmpty()) filename = "linked.pdf";
            const auto key = QCryptographicHash::hash(url.toString(QUrl::FullyEncoded).toUtf8(),
                QCryptographicHash::Sha256).toHex().left(12);
            const auto localPath = directory + "/" + key + "-" + filename;
            QSaveFile file(localPath);
            if (file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit()) {
                openPdf(localPath);
            } else {
                statusBar()->showMessage("Could not cache downloaded PDF: " + file.errorString());
            }
            reply->deleteLater();
        });
    }

    QPdfDocument *doc = nullptr;
    QPdfView *view = nullptr;
    InfiniteCanvas *canvas = nullptr;
    QSpinBox *page = nullptr;
    QLabel *documentName = nullptr;
    QNetworkAccessManager network;
    QTimer saveTimer;
    QString pdfPath;
    Destination pending;
    bool hasPending = false;
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("pinpoint-canvas");
    QApplication::setOrganizationName("Barath207");
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("url-or-pdf", "PDF URL or local file");
    parser.process(app);

    const QString serverName = "pinpoint-canvas-instance";
    QLocalSocket socket;
    socket.connectToServer(serverName);
    if (socket.waitForConnected(120)) {
        if (!parser.positionalArguments().isEmpty()) {
            socket.write(parser.positionalArguments().first().toUtf8());
            socket.flush();
            socket.waitForBytesWritten(500);
        }
        return 0;
    }

    QLocalServer::removeServer(serverName);
    QLocalServer server;
    server.listen(serverName);
    Window window;
    QObject::connect(&server, &QLocalServer::newConnection, &window, [&] {
        while (auto *client = server.nextPendingConnection()) {
            QObject::connect(client, &QLocalSocket::readyRead, &window, [&window, client] {
                window.openArg(QString::fromUtf8(client->readAll()));
                client->deleteLater();
            });
        }
    });
    if (!parser.positionalArguments().isEmpty())
        window.openArg(parser.positionalArguments().first());
    window.show();
    return app.exec();
}

#include "main.moc"
