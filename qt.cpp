#include <QDebug>
#include <QAction>
#include <QStatusBar>
#include <QHBoxLayout>
#include <QSpinBox>
#include <QFontComboBox>
#include <QTextTable>
#include <QColorDialog>
#include <QInputDialog>
#include <QPrintDialog>
#include <QPrinter>
#include <QMessageBox>
#include <QFileDialog>
#include <QLabel>
#include <QToolBar>
#include <QTextEdit>
#include <QCloseEvent>
#include <QMainWindow>
#include <QApplication>
extern "C" bool action(int);
extern "C" void setup(const char*);
struct Window:QMainWindow{
 void closeEvent(QCloseEvent*e) override{if(action(99))e->accept();else e->ignore();}
};
Window*w;
QTextEdit*t;
QToolBar*a,*b;
QLabel*status;
QString path;
extern "C" void button(const char*name,const char*key,int i){
 auto bar=i<8?a:b;
 if(i==5||i==12||i==16||i==19)bar->addSeparator();
 auto item=bar->addAction(QString::fromUtf8(name),[i]{action(i);});
 item->setShortcut(QKeySequence(key));
 if(i>=8&&i<=10){
 QFont f=item->font();f.setBold(i==8);f.setItalic(i==9);f.setUnderline(i==10);item->setFont(f);
 }
}
extern "C" const char* ui(int i,const char*value){
 static QByteArray out;
 QString s=QString::fromUtf8(value),r;
 QTextCharFormat f;
 switch(i){
 case 100:r=path;break;
 case 101:r=QFileDialog::getOpenFileName(w,"Buka dokumen",{},"Dokumen (*.html *.htm *.txt *.docx)");break;
 case 102:{
 QFileDialog d(w,"Simpan HTML atau ekspor salinan");
 d.setAcceptMode(QFileDialog::AcceptSave);
 d.setNameFilters({"HTML (*.html)","Word (*.docx)","Teks (*.txt)"});
 d.setDefaultSuffix("html");
 QObject::connect(&d,&QFileDialog::filterSelected,[&](QString x){d.setDefaultSuffix(x.section("*.",1).chopped(1));});
 if(d.exec())r=d.selectedFiles().first();break;}
 case 103:t->setHtml(s);break;
 case 104:t->setPlainText(s);break;
 case 105:path=s;t->document()->setModified(false);w->setWindowModified(false);
 w->setWindowTitle((s.isEmpty()?"Dokumen baru":QFileInfo(s).fileName())+QString("[*]  —  Lembar"));break;
 case 106:r=t->toHtml();break;
 case 107:r=t->toPlainText();break;
 case 108:if(t->document()->isModified()){
 auto v=QMessageBox::question(w,"Lembar","Simpan perubahan dalam HTML sebelum melanjutkan?",QMessageBox::Save|QMessageBox::Discard|QMessageBox::Cancel);
 r=v==QMessageBox::Save?"save":v==QMessageBox::Discard?"":"cancel";}break;
 case 109:status->setText(s);break;
 case 110:w->statusBar()->showMessage(s,6000);break;
 case 111:if(t->document()->isModified())r="dirty";break;
 case 112:QMessageBox::warning(w,"Operasi gagal",s);break;
 case 4:{QPrinter p(QPrinter::HighResolution);p.setPageSize(QPageSize(QPageSize::A4));QPrintDialog d(&p,w);if(d.exec())t->print(&p);break;}
 case 5:t->undo();break;
 case 6:t->redo();break;
 case 7:{auto q=QInputDialog::getText(w,"Cari","Teks");if(!q.isEmpty()&&!t->find(q)){t->moveCursor(QTextCursor::Start);if(!t->find(q))w->statusBar()->showMessage("Tidak ditemukan",3000);}break;}
 case 8:f.setFontWeight(t->fontWeight()>=QFont::Bold?QFont::Normal:QFont::Bold);break;
 case 9:f.setFontItalic(!t->fontItalic());break;
 case 10:f.setFontUnderline(!t->fontUnderline());break;
 case 11:{auto c=QColorDialog::getColor(t->textColor(),w);if(c.isValid())f.setForeground(c);break;}
 case 12:t->setAlignment(Qt::AlignLeft);break;
 case 13:t->setAlignment(Qt::AlignCenter);break;
 case 14:t->setAlignment(Qt::AlignRight);break;
 case 15:t->setAlignment(Qt::AlignJustify);break;
 case 16:case 17:t->textCursor().createList(i==16?QTextListFormat::ListDisc:QTextListFormat::ListDecimal);break;
 case 18:{QTextTableFormat fmt;fmt.setCellPadding(6);fmt.setWidth(QTextLength(QTextLength::PercentageLength,100));t->textCursor().insertTable(3,3,fmt);break;}
 case 19:t->zoomOut();break;
 case 20:t->zoomIn();break;
 }
 if(!f.isEmpty())t->mergeCurrentCharFormat(f);
 out=r.toUtf8();return out.constData();
}
extern "C" int run(const char*file){
 int argc=1;char arg[]="lembar";char*argv[]={arg,nullptr};QApplication app(argc,argv);
 Window window;w=&window;w->resize(1130,800);
 a=w->addToolBar("Berkas");a->setMovable(false);a->setObjectName("top");
 auto logo=new QLabel("  LEMBAR   ");a->addWidget(logo);
 w->addToolBarBreak();b=w->addToolBar("Format");b->setMovable(false);
 auto font=new QFontComboBox;b->addWidget(font);
 auto size=new QSpinBox;size->setRange(6,144);size->setValue(12);b->addWidget(size);
 auto base=new QWidget;w->setCentralWidget(base);auto layout=new QHBoxLayout(base);
 t=new QTextEdit;t->setMaximumWidth(840);layout->addWidget(t);
 t->setFont(QFont("Liberation Serif",12));t->document()->setDocumentMargin(65);
 font->setCurrentFont(t->font());
 status=new QLabel;w->statusBar()->addPermanentWidget(status);
 app.setStyleSheet("QMainWindow{background:#dde4ee} QToolBar{padding:6px;background:#f8fafc;border:none;spacing:3px} QToolButton{padding:6px;color:#213755;border-radius:4px} QToolButton:hover{background:#dceafa} #top,QStatusBar{background:#164580} #top QToolButton,#top QLabel,QStatusBar QLabel{color:white} #top QToolButton:hover{background:#3066a7} #top QLabel{font-weight:bold;letter-spacing:2px} QTextEdit{background:white;color:#182130;border:1px solid #c3cfde;selection-background-color:#437ac1}");
 QObject::connect(t,&QTextEdit::textChanged,[]{action(98);});
 QObject::connect(t->document(),&QTextDocument::modificationChanged,w,&QWidget::setWindowModified);
 QObject::connect(font,&QFontComboBox::currentFontChanged,[](QFont f){t->setFontFamily(f.family());t->setFocus();});
 QObject::connect(size,qOverload<int>(&QSpinBox::valueChanged),[](int v){t->setFontPointSize(v);});
 QObject::connect(t,&QTextEdit::currentCharFormatChanged,[=](QTextCharFormat f){QSignalBlocker x(font),y(size);font->setCurrentFont(f.font());size->setValue(f.font().pointSize());});
 setup(file);
 if(qEnvironmentVariableIsSet("LEMBAR_TEST")){
 t->selectAll();action(8);auto html=t->toHtml();t->setHtml(html);
 return t->toPlainText().trimmed()=="Halo dunia"&&t->toHtml().contains("font-weight:600")?0:1;}
 w->show();t->setFocus();return app.exec();
}
