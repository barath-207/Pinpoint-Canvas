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
#include <QFileDialog>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QColorDialog>
#include <QSpinBox>
#include <QStatusBar>
#include <QLabel>
#include <QVBoxLayout>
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
#include <cmath>

struct Destination { int page=0; qreal zoom=0; QPointF point; bool hasPage=false,hasZoom=false,hasPoint=false; };
static Destination parseDestination(const QUrl &u) {
    Destination d; const auto parts=u.fragment(QUrl::FullyDecoded).split('&',Qt::SkipEmptyParts);
    for(const auto &part:parts){int eq=part.indexOf('=');if(eq<0)continue;auto k=part.left(eq).toLower(),v=part.mid(eq+1);
        if(k=="page"){bool ok=false;int p=v.toInt(&ok);if(ok&&p>0){d.page=p-1;d.hasPage=true;}}
        if(k=="zoom"){auto a=v.split(',');bool ok=false;double z=a.value(0).toDouble(&ok);if(ok&&z>0){d.zoom=z/100.0;d.hasZoom=true;}
            if(a.size()>=3){bool xok=false,yok=false;double x=a[1].toDouble(&xok),y=a[2].toDouble(&yok);if(xok&&yok){d.point=QPointF(x*.75,y*.75);d.hasPoint=true;}}}
    } return d;
}
static bool isPdfUrl(const QUrl &u){return u.path().endsWith(".pdf",Qt::CaseInsensitive);}
class InfiniteCanvas final:public QGraphicsView{
    Q_OBJECT
public:
    explicit InfiniteCanvas(QWidget*p=nullptr):QGraphicsView(p){auto*s=new QGraphicsScene(this);s->setSceneRect(-100000,-100000,200000,200000);setScene(s);setRenderHint(QPainter::Antialiasing);setTransformationAnchor(AnchorUnderMouse);setFrameShape(QFrame::NoFrame);setBackgroundBrush(QColor("#f5f0e5"));}
    void setColour(QColor c){colour=c;eraser=false;} void setWidth(qreal w){width=w;} void setEraser(bool e){eraser=e;}
    QJsonArray data()const{QJsonArray a;for(auto*i:strokes){QJsonObject o;QJsonArray pts;auto p=i->path();for(int n=0;n<p.elementCount();++n){auto e=p.elementAt(n);pts.append(QJsonArray{e.x,e.y});}o["points"]=pts;o["colour"]=i->pen().color().name(QColor::HexArgb);o["width"]=i->pen().widthF();a.append(o);}return a;}
    void restore(QJsonArray a){clear();for(auto v:a){auto o=v.toObject();QPainterPath p;auto pts=o["points"].toArray();for(int n=0;n<pts.size();++n){auto q=pts[n].toArray();if(q.size()!=2)continue;QPointF pt(q[0].toDouble(),q[1].toDouble());if(n==0)p.moveTo(pt);else p.lineTo(pt);}auto*i=scene()->addPath(p,QPen(QColor(o["colour"].toString()),o["width"].toDouble(3),Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));strokes<<i;}}
    void clear(){for(auto*i:strokes){scene()->removeItem(i);delete i;}strokes.clear();}
    void undo(){if(!strokes.isEmpty()){auto*i=strokes.takeLast();scene()->removeItem(i);delete i;emit changed();}}
signals:void changed();
protected:
    void drawBackground(QPainter*p,const QRectF&r)override{p->fillRect(r,QColor("#f5f0e5"));p->setPen(QPen(QColor(190,181,162,75),.8));for(qreal x=std::floor(r.left()/24)*24;x<r.right();x+=24)for(qreal y=std::floor(r.top()/24)*24;y<r.bottom();y+=24)p->drawPoint(QPointF(x,y));}
    void mousePressEvent(QMouseEvent*e)override{if(e->button()==Qt::MiddleButton||(e->button()==Qt::LeftButton&&(e->modifiers()&Qt::AltModifier))){pan=true;last=e->pos();setCursor(Qt::ClosedHandCursor);return;}if(e->button()==Qt::LeftButton){if(eraser){for(auto*it:items(e->pos()))if(auto*pi=qgraphicsitem_cast<QGraphicsPathItem*>(it)){scene()->removeItem(pi);strokes.removeAll(pi);delete pi;}emit changed();return;}path=QPainterPath(mapToScene(e->pos()));active=scene()->addPath(path,QPen(colour,width,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));strokes<<active;return;}QGraphicsView::mousePressEvent(e);}
    void mouseMoveEvent(QMouseEvent*e)override{if(pan){auto d=e->pos()-last;last=e->pos();horizontalScrollBar()->setValue(horizontalScrollBar()->value()-d.x());verticalScrollBar()->setValue(verticalScrollBar()->value()-d.y());return;}if(active&&(e->buttons()&Qt::LeftButton)){path.lineTo(mapToScene(e->pos()));active->setPath(path);return;}QGraphicsView::mouseMoveEvent(e);}
    void mouseReleaseEvent(QMouseEvent*e)override{if(pan){pan=false;unsetCursor();return;}if(e->button()==Qt::LeftButton){active=nullptr;emit changed();return;}QGraphicsView::mouseReleaseEvent(e);}
    void wheelEvent(QWheelEvent*e)override{if(e->modifiers()&Qt::ControlModifier){qreal f=e->angleDelta().y()>0?1.12:1/1.12;scale(f,f);return;}QGraphicsView::wheelEvent(e);}
private:QColor colour=QColor("#b58a13");qreal width=3;bool eraser=false,pan=false;QPoint last;QPainterPath path;QGraphicsPathItem*active=nullptr;QList<QGraphicsPathItem*>strokes;
};
class Window final:public QMainWindow{
public:
    Window(){setWindowTitle("Pinpoint Canvas");resize(1500,920);setStyleSheet("QMainWindow{background:#111827;color:#eee}QToolBar{background:#111827;border:0;border-bottom:1px solid #293548;spacing:8px;padding:7px}QToolButton{color:#e8edf5;background:transparent;border:1px solid transparent;border-radius:7px;padding:7px 10px}QToolButton:hover{background:#243248}QSplitter::handle{background:#263448;width:5px}QStatusBar{background:#111827;color:#aab6c8}");
        doc=new QPdfDocument(this);build();timer.setSingleShot(true);timer.setInterval(1000);connect(&timer,&QTimer::timeout,this,[this]{save();});connect(canvas,&InfiniteCanvas::changed,this,[this]{if(!pdfPath.isEmpty())timer.start();});}
    void openArg(QString arg){QUrl u(arg);if((u.scheme()=="http"||u.scheme()=="https")&&u.isValid()){if(isPdfUrl(u)){pending=parseDestination(u);hasPending=true;download(u);}else QDesktopServices::openUrl(u);return;}if(QFileInfo::exists(arg))openPdf(arg);}
private:
    void build(){auto*bar=addToolBar("Main");bar->setMovable(false);auto*brand=new QLabel("  ✦  Pinpoint Canvas  ");brand->setStyleSheet("color:#e3b95c;font-size:17px;font-weight:700");bar->addWidget(brand);
        auto add=[&](QString t,auto fn){auto*b=new QToolButton;b->setText(t);bar->addWidget(b);connect(b,&QToolButton::clicked,this,fn);};
        add("Open PDF",[this]{auto f=QFileDialog::getOpenFileName(this,"Open PDF",{},"PDF (*.pdf)");if(!f.isEmpty())openPdf(f);});add("Undo",[this]{canvas->undo();});add("Save",[this]{save();});
        auto*split=new QSplitter(Qt::Horizontal);auto*left=new QWidget;auto*lv=new QVBoxLayout(left);lv->setContentsMargins(0,0,0,0);auto*pb=new QToolBar;pb->setMovable(false);pb->addWidget(new QLabel("  PDF DOCUMENT  "));page=new QSpinBox;page->setPrefix("Page ");page->setMinimum(1);pb->addWidget(page);lv->addWidget(pb);view=new QPdfView;view->setDocument(doc);view->setPageMode(QPdfView::PageMode::MultiPage);view->setZoomMode(QPdfView::ZoomMode::FitToWidth);lv->addWidget(view);connect(page,qOverload<int>(&QSpinBox::valueChanged),this,[this](int p){view->pageNavigator()->jump(p-1,QPointF(),0);});connect(doc,&QPdfDocument::pageCountChanged,this,[this](int n){page->setMaximum(qMax(1,n));});connect(view->pageNavigator(),&QPdfPageNavigator::currentPageChanged,this,[this](int p){page->blockSignals(true);page->setValue(p+1);page->blockSignals(false);});
        auto*right=new QWidget;auto*rv=new QVBoxLayout(right);rv->setContentsMargins(0,0,0,0);auto*cb=new QToolBar;cb->setMovable(false);cb->addWidget(new QLabel("  INFINITE CANVAS  "));
        auto tool=[&](QString t,auto fn){auto*b=new QToolButton;b->setText(t);cb->addWidget(b);connect(b,&QToolButton::clicked,this,fn);};tool("Pen",[this]{canvas->setEraser(false);});tool("Eraser",[this]{canvas->setEraser(true);});tool("Colour",[this]{auto c=QColorDialog::getColor(QColor("#b58a13"),this);if(c.isValid())canvas->setColour(c);});tool("Thin",[this]{canvas->setWidth(2);});tool("Thick",[this]{canvas->setWidth(5);});rv->addWidget(cb);canvas=new InfiniteCanvas;rv->addWidget(canvas);split->addWidget(left);split->addWidget(right);split->setSizes({650,850});setCentralWidget(split);statusBar()->showMessage("Ready · Open a PDF or launch from an external PDF link");}
    QString workspace(){auto d=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/workspaces";QDir().mkpath(d);auto h=QCryptographicHash::hash(pdfPath.toUtf8(),QCryptographicHash::Sha256).toHex();return d+"/"+h+".json";}
    void save(){if(pdfPath.isEmpty())return;QJsonObject o;o["pdf"]=pdfPath;o["strokes"]=canvas->data();o["page"]=view->pageNavigator()->currentPage();o["zoom"]=view->zoomFactor();QFile f(workspace());if(f.open(QIODevice::WriteOnly)){f.write(QJsonDocument(o).toJson(QJsonDocument::Compact));statusBar()->showMessage("Workspace saved",2000);}}
    void restore(){QFile f(workspace());if(!f.open(QIODevice::ReadOnly)){canvas->clear();return;}auto o=QJsonDocument::fromJson(f.readAll()).object();canvas->restore(o["strokes"].toArray());int p=o["page"].toInt();if(p>=0&&p<doc->pageCount())view->pageNavigator()->jump(p,QPointF(),o["zoom"].toDouble());}
    void openPdf(QString f){doc->close();auto e=doc->load(f);if(e!=QPdfDocument::Error::None){statusBar()->showMessage("Could not load PDF");return;}pdfPath=f;setWindowTitle("Pinpoint Canvas · "+QFileInfo(f).fileName());restore();if(hasPending){int p=qBound(0,pending.page,qMax(0,doc->pageCount()-1));qreal z=pending.hasZoom?pending.zoom*1.333333:0;view->pageNavigator()->jump(p,pending.hasPoint?pending.point:QPointF(),z);hasPending=false;}}
    void download(QUrl u){statusBar()->showMessage("Downloading linked PDF…");QNetworkRequest req(u);req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::NoLessSafeRedirectPolicy);auto*r=net.get(req);connect(r,&QNetworkReply::finished,this,[this,r,u]{auto bytes=r->readAll();if(r->error()!=QNetworkReply::NoError){statusBar()->showMessage("Download failed: "+r->errorString());r->deleteLater();return;}auto d=QStandardPaths::writableLocation(QStandardPaths::CacheLocation)+"/pdf";QDir().mkpath(d);auto name=QFileInfo(u.path()).fileName();if(name.isEmpty())name="linked.pdf";auto path=d+"/"+name;QFile f(path);if(f.open(QIODevice::WriteOnly)){f.write(bytes);f.close();openPdf(path);}r->deleteLater();});}
    QPdfDocument*doc=nullptr;QPdfView*view=nullptr;InfiniteCanvas*canvas=nullptr;QSpinBox*page=nullptr;QNetworkAccessManager net;QTimer timer;QString pdfPath;Destination pending;bool hasPending=false;
};
int main(int argc,char**argv){QApplication app(argc,argv);QApplication::setApplicationName("pinpoint-canvas");QApplication::setOrganizationName("Barath207");QCommandLineParser p;p.addHelpOption();p.addVersionOption();p.addPositionalArgument("url-or-pdf","PDF URL or local file");p.process(app);const QString serverName="pinpoint-canvas-instance";QLocalSocket sock;sock.connectToServer(serverName);if(sock.waitForConnected(120)){if(!p.positionalArguments().isEmpty()){sock.write(p.positionalArguments().first().toUtf8());sock.flush();sock.waitForBytesWritten(500);}return 0;}QLocalServer::removeServer(serverName);QLocalServer server;server.listen(serverName);Window w;QObject::connect(&server,&QLocalServer::newConnection,&w,[&]{while(auto*s=server.nextPendingConnection()){QObject::connect(s,&QLocalSocket::readyRead,&w,[&w,s]{w.openArg(QString::fromUtf8(s->readAll()));s->deleteLater();});}});if(!p.positionalArguments().isEmpty())w.openArg(p.positionalArguments().first());w.show();return app.exec();}

#include "main.moc"
