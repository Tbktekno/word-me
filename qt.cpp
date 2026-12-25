#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QColorDialog>
#include <QDebug>
#include <QFileDialog>
#include <QFontComboBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPrintDialog>
#include <QPrinter>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSpinBox>
#include <QStatusBar>
#include <QTextEdit>
#include <QTextTable>
#include <QToolBar>
extern "C" bool action(int);
extern "C" void setup(const char *);
struct Window : QMainWindow {
  void closeEvent(QCloseEvent *e) override {
    if (action(99))
      e->accept();
    else
      e->ignore();
  }
};
Window *w;
QTextEdit *t;
QLabel *status;
QString path;
#include "icons.h"
#include <QAbstractTextDocumentLayout>
#include <QBuffer>
#include <QPointer>
#include <QCheckBox>
#include <QCompleter>
#include <QDate>
#include <QDialogButtonBox>
#include <QDir>
#include <QDockWidget>
#include <QFontDatabase>
#include <QFormLayout>
#include <QGraphicsProxyWidget>
#include <QGraphicsView>
#include <QGridLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMimeData>
#include <QPageLayout>
#include <QPainter>
#include <QPrintPreviewDialog>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScrollBar>
#include <QShortcut>
#include <QSlider>
#include <QStackedWidget>
#include <QStyleFactory>
#include <QTabBar>
#include <QTextBlock>
#include <QTextDocumentFragment>
#include <QTextList>
#include <QTimer>
#include <QToolButton>
#include <QWheelEvent>
using Fn = std::function<void()>;
using namespace Qt;
QGraphicsView *view;
QSlider *zoom;
QLabel *pageLabel, *title, *percent;
QTabBar *tabs;
QStackedWidget *ribbons;
QFontComboBox *fontBox;
QSpinBox *points;
QListWidget *outline;
QDockWidget *dock;
QLineEdit *search;
QCheckBox *autosave;
QMap<QString, Fn> commands;
QList<QToolButton *> toggles;
QSize paper(794, 1123);
int margin = 96;
QColor ink("#215da9");
QString header, footer, baseline;
bool numbers = false;
QTextCharFormat copied;
QIcon icon(QString id, QString color = "#27384a") {
  QPixmap pm;
  pm.loadFromData(
      QByteArray(icons.value(id)).replace("currentColor", color.toLatin1()),
      "SVG");
  return QIcon(pm);
}
QString imageData(QImage img) {
  QByteArray data;
  QBuffer buf(&data);
  buf.open(QIODevice::WriteOnly);
  img.save(&buf, "PNG");
  return "data:image/png;base64," + data.toBase64();
}
void insertImage(QImage img) {
  if (img.isNull())
    return;
  QTextImageFormat f;
  f.setName(imageData(img));
  f.setWidth(qMin(img.width(), paper.width() - 2 * margin));
  t->textCursor().insertImage(f);
}
void decorate(QPainter &p, int page) {
  p.save();
  p.setPen(QColor("#586676"));
  p.setFont(QFont("Liberation Sans", 10));
  p.drawText(margin, margin / 2, header);
  p.drawText(margin, paper.height() - margin / 2, footer);
  if (numbers)
    p.drawText(paper.width() - margin - 20, paper.height() - margin / 2,
               QString::number(page));
  p.restore();
}
struct Editor : QTextEdit {
  void insertFromMimeData(const QMimeData *m) override {
    if (m->hasImage())
      insertImage(qvariant_cast<QImage>(m->imageData()));
    else
      QTextEdit::insertFromMimeData(m);
  }
  void wheelEvent(QWheelEvent *e) override { e->ignore(); }
  void keyPressEvent(QKeyEvent *e) override {
    bool clearBreak = e->key() == Key_Return &&
                      textCursor().blockFormat().pageBreakPolicy().testFlag(
                          QTextFormat::PageBreak_AlwaysBefore);
    QTextEdit::keyPressEvent(e);
    if (clearBreak) {
      QTextBlockFormat fmt;
      fmt.setPageBreakPolicy(QTextFormat::PageBreak_Auto);
      textCursor().mergeBlockFormat(fmt);
    }
  }
  void paintEvent(QPaintEvent *e) override {
    QTextEdit::paintEvent(e);
    QPainter p(viewport());
    int h = paper.height();
    for (int i = e->rect().top() / h; i <= e->rect().bottom() / h; i++) {
      p.save();
      p.translate(0, i * h);
      decorate(p, i + 1);
      if (i)
        p.fillRect(0, 0, width(), 10, QColor("#e9ebef"));
      p.restore();
    }
  }
};
struct Ruler : QWidget{void paintEvent(QPaintEvent *) override{QPainter p(this);
p.setFont(QFont("Liberation Sans", 7));
double z = zoom->value() / 100.;
p.translate(view->mapFromScene(0, 0).x(), 0);
p.fillRect(QRectF(0, 3, paper.width() * z, 18), QColor("#d3d7de"));
p.fillRect(QRectF(margin *z, 3, (paper.width() - 2 * margin) * z, 18), white);
p.setPen(QColor("#687483"));
for (int i = -32; i < 128; i++) {
  double x = (margin + i * 9.45) * z;
  if (x < 0 || x > paper.width() * z)
    continue;
  if (i % 4 == 0 && i)
    p.drawText(QRectF(x - 10, 3, 20, 18), AlignCenter,
               QString::number(qAbs(i / 4)));
  else
    p.drawLine(QPointF(x, 11), QPointF(x, i % 2 ? 13 : 15));
}
p.setBrush(white);
for (int x : {margin, paper.width() - margin}) {
  int k = x * z;
  p.drawPolygon(
      QPolygon({QPoint(k - 5, 21), QPoint(k, 15), QPoint(k + 5, 21)}));
}
}
}
*ruler;
void pageInfo() {
  pageLabel->setText(QString("Page %1 of %2")
                         .arg(t->cursorRect().y() / paper.height() + 1)
                         .arg(t->document()->pageCount()));
}
void paginate() {
  auto d = t->document();
  if (d->documentMargin() != margin)
    d->setDocumentMargin(margin);
  if (d->pageSize() != paper)
    d->setPageSize(paper);
  int h = d->pageCount() * paper.height();
  if (t->size() != QSize(paper.width(), h)) {
    t->setLineWrapColumnOrWidth(paper.width());
    t->setFixedSize(paper.width(), h);
    d->setPageSize(paper);
  }
  view->setSceneRect(-20, -10, paper.width() + 40, h + 32);
  t->viewport()->update();
  ruler->update();
  pageInfo();
}
void resetLayout(QString html = {}) {
  paper = {794, 1123};
  margin = 96;
  header.clear();
  footer.clear();
  numbers = false;
  auto match =
      QRegularExpression("<!--Lembar ([0-9]+) ([0-9]+) ([0-9]+) ([01]) "
                         "([A-Za-z0-9+/=]*) ([A-Za-z0-9+/=]*)-->")
          .match(html);
  if (match.hasMatch()) {
    paper = {qBound(700, match.captured(1).toInt(), 1600),
             qBound(700, match.captured(2).toInt(), 1600)};
    margin = qBound(24, match.captured(3).toInt(), 200);
    numbers = match.captured(4) == "1";
    auto h = QByteArray::fromBase64(match.captured(5).toLatin1());
    header = QString::fromStdString(h.toStdString());
    auto f = QByteArray::fromBase64(match.captured(6).toLatin1());
    footer = QString::fromStdString(f.toStdString());
  }
}
QString metadata() {
  return QString("<!--Lembar %1 %2 %3 %4 %5 %6-->")
      .arg(paper.width())
      .arg(paper.height())
      .arg(margin)
      .arg(int(numbers))
      .arg(QString(header.toUtf8().toBase64()),
           QString(footer.toUtf8().toBase64()));
}
void configure(QPrinter &p) {
  p.setFullPage(true);
  p.setPageSize(
      QPageSize(QSizeF(paper.width() * 25.4 / 96, paper.height() * 25.4 / 96),
                QPageSize::Millimeter, "Lembar", QPageSize::ExactMatch));
}
void printDoc(QPrinter *p) {
  QPainter painter(p);
  if (!painter.isActive()) {
    QMessageBox::warning(w, "Print", "Unable to open the print destination.");
    return;
  }
  int first = qMax(1, p->fromPage()), last = t->document()->pageCount();
  if (p->toPage())
    last = qMin(last, p->toPage());
  for (int i = first; i <= last; i++) {
    if (i != first)
      p->newPage();
    painter.save();
    painter.scale(double(p->width()) / paper.width(),
                  double(p->height()) / paper.height());
    decorate(painter, i);
    int y = (i - 1) * paper.height();
    painter.translate(0, -y);
    t->document()->drawContents(&painter,
                                QRectF(0, y, paper.width(), paper.height()));
    painter.restore();
  }
}
void preview() {
  QPrinter p(QPrinter::HighResolution);
  configure(p);
  QPrintPreviewDialog dialog(&p, w);
  QObject::connect(&dialog, &QPrintPreviewDialog::paintRequested, printDoc);
  dialog.exec();
}
void pdf() {
  QString file = QFileDialog::getSaveFileName(w, "Export PDF", "Document.pdf",
                                              "PDF (*.pdf)");
  if (file.isEmpty())
    return;
  QPrinter p(QPrinter::HighResolution);
  p.setOutputFormat(QPrinter::PdfFormat);
  p.setOutputFileName(file);
  configure(p);
  printDoc(&p);
}
QVector<QString> keys, labels;
extern "C" void button(const char *name, const char *key, int i) {
  keys << QString(key);
  labels << QString(name);
  if (*key)
    QObject::connect(new QShortcut(QKeySequence(key), w), &QShortcut::activated,
                     [i] { action(i); });
}
extern "C" const char *ui(int i, const char *value) {
  static QByteArray out;
  QString s = QString::fromUtf8(value), r;
  QTextCharFormat f;
  switch (i) {
  case 202:
    r = QInputDialog::getMultiLineText(
        w, "Mail Merge",
        "Enter one name per line. The merged letters replace the document. "
        "You can undo this change.");
    break;
  case 203: {
    auto c = t->textCursor();
    c.beginEditBlock();
    c.select(QTextCursor::Document);
    c.insertHtml(s);
    c.endEditBlock();
    break;
  }
  case 210:
    if (s.isEmpty())
      QMessageBox::information(w, "Spelling",
                               "Install a Hunspell dictionary first.");
    else
      r = QInputDialog::getItem(w, "Check Spelling", "Hunspell dictionary",
                                s.split('\n'), 0, false);
    break;
  case 211: {
    if (s.isEmpty()) {
      QMessageBox::information(w, "Spelling", "All words were recognized.");
      break;
    }
    auto word = QInputDialog::getItem(
        w, "Spelling",
        "Select an unrecognized word to find it in the document.",
        s.split('\n'), 0, false);
    if (!word.isEmpty()) {
      auto c = t->document()->find(word, 0,
                                   QTextDocument::FindWholeWords |
                                       QTextDocument::FindCaseSensitively);
      if (!c.isNull())
        t->setTextCursor(c);
    }
    break;
  }
  case 212:
    r = baseline;
    break;
  case 213: {
    QDialog d(w);
    d.setWindowTitle("Compare Text with Original");
    d.resize(730, 580);
    QVBoxLayout l(&d);
    QTextEdit report;
    report.setReadOnly(true);
    report.setHtml(s);
    l.addWidget(&report);
    d.exec();
    break;
  }
  case 223: {
    QSettings prefs("Lembar", "Lembar");
    auto paths = prefs.value("recent").toStringList();
    paths.removeAll(s);
    paths.prepend(s);
    prefs.setValue("recent", QStringList(paths.mid(0, 12)));
    break;
  }
  case 220: {
    auto paths = QSettings("Lembar", "Lembar").value("recent").toStringList();
    if (paths.isEmpty())
      QMessageBox::information(w, "Recent", "No recent documents.");
    else
      r = QInputDialog::getItem(w, "Recent", "Open Document", paths, 0, false);
    break;
  }
  case 221: {
    auto name = QInputDialog::getItem(
        w, "Templates", "Start from a template",
        {"Report", "Business Letter", "Meeting Minutes", "Resume"}, 0, false);
    if (name.isEmpty())
      break;
    r = "<h1 style='color:#194f8d'>" + name + "</h1>";
    if (name == "Report")
      r += "<p>Author · Date</p><h2>Summary</h2><p>Write a short summary "
           "here.</p><h2>Findings</h2><p>Describe your "
           "findings.</p><h2>Recommendations</h2>";
    if (name == "Business Letter")
      r += "<p>Reference number</p><p>Dear {{name}},</p><p>Write your letter "
           "here.</p><p>Sincerely,</p><p>Name and title</p>";
    if (name == "Meeting Minutes")
      r += "<p>Date and "
           "location</p><h2>Attendees</h2><p>Names</p><h2>Agenda</"
           "h2><ol><li>Discussion topic</li></ol><h2>Decisions</h2><h2>Action "
           "Items</h2>";
    if (name == "Resume")
      r += "<p>Full name · Email · Phone</p><h2>Profile</h2><p>Summary of "
           "skills</p><h2>Experience</h2><p>Position and "
           "dates</p><h2>Education</h2><h2>Skills</h2>";
    break;
  }
  case 222:
    t->document()->setModified(true);
    break;
  case 100:
    r = path;
    break;
  case 101:
    r = QFileDialog::getOpenFileName(
        w, "Open Document", {}, "Document (*.html *.htm *.txt *.odt *.docx)");
    break;
  case 102: {
    QFileDialog d(w, "Save HTML or Export a Copy");
    d.setAcceptMode(QFileDialog::AcceptSave);
    d.setNameFilters({"HTML (*.html)", "Word (*.docx)", "OpenDocument (*.odt)",
                      "Text (*.txt)"});
    d.setDefaultSuffix("html");
    QObject::connect(&d, &QFileDialog::filterSelected, [&](QString x) {
      d.setDefaultSuffix(x.section("*.", 1).chopped(1));
    });
    if (d.exec())
      r = d.selectedFiles().first();
    break;
  }
  case 103:
    resetLayout(s);
    t->setHtml(s);
    t->moveCursor(QTextCursor::Start);
    baseline = t->toPlainText();
    paginate();
    break;
  case 104:
    resetLayout();
    t->setPlainText(s);
    t->moveCursor(QTextCursor::Start);
    baseline = s;
    paginate();
    break;
  case 105:
    path = s;
    if (path.isEmpty())
      autosave->setChecked(false);
    title->setText(s.isEmpty() ? "Document 1   ·   Lembar"
                               : QFileInfo(s).fileName());
    t->document()->setModified(false);
    w->setWindowModified(false);
    w->setWindowTitle((s.isEmpty() ? "New Document" : QFileInfo(s).fileName()) +
                      QString("[*]  —  Lembar"));
    break;
  case 106:
    r = t->toHtml() + metadata();
    break;
  case 107:
    r = t->toPlainText();
    break;
  case 108:
    if (t->document()->isModified()) {
      auto v = QMessageBox::question(
          w, "Lembar", "Save changes as HTML before continuing?",
          QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
      r = v == QMessageBox::Save      ? "save"
          : v == QMessageBox::Discard ? ""
                                      : "cancel";
    }
    break;
  case 109:
    status->setText(s);
    break;
  case 110:
    w->statusBar()->showMessage(s, 6000);
    break;
  case 111:
    if (t->document()->isModified())
      r = "dirty";
    break;
  case 112:
    QMessageBox::warning(w, "Operation Failed", s);
    break;
  case 4: {
    QPrinter p(QPrinter::HighResolution);
    configure(p);
    QPrintDialog d(&p, w);
    if (d.exec())
      printDoc(&p);
    break;
  }
  case 5:
    t->undo();
    break;
  case 6:
    t->redo();
    break;
  case 7: {
    auto q = QInputDialog::getText(w, "Find", "Text");
    if (!q.isEmpty() && !t->find(q)) {
      t->moveCursor(QTextCursor::Start);
      if (!t->find(q))
        w->statusBar()->showMessage("No matches found", 3000);
    }
    break;
  }
  case 8:
    f.setFontWeight(t->fontWeight() >= QFont::Bold ? QFont::Normal
                                                   : QFont::Bold);
    break;
  case 9:
    f.setFontItalic(!t->fontItalic());
    break;
  case 10:
    f.setFontUnderline(!t->fontUnderline());
    break;
  case 11: {
    auto c = QColorDialog::getColor(t->textColor(), w);
    if (c.isValid())
      f.setForeground(c);
    break;
  }
  case 12:
    t->setAlignment(Qt::AlignLeft);
    break;
  case 13:
    t->setAlignment(Qt::AlignCenter);
    break;
  case 14:
    t->setAlignment(Qt::AlignRight);
    break;
  case 15:
    t->setAlignment(Qt::AlignJustify);
    break;
  case 16:
  case 17:
    t->textCursor().createList(i == 16 ? QTextListFormat::ListDisc
                                       : QTextListFormat::ListDecimal);
    break;
  case 18: {
    QTextTableFormat fmt;
    fmt.setCellPadding(6);
    fmt.setWidth(QTextLength(QTextLength::PercentageLength, 100));
    t->textCursor().insertTable(3, 3, fmt);
    break;
  }
  case 19:
    zoom->setValue(zoom->value() - 10);
    break;
  case 20:
    zoom->setValue(zoom->value() + 10);
    break;
  }
  if (!f.isEmpty())
    t->mergeCurrentCharFormat(f);
  out = r.toUtf8();
  return out.constData();
}
void changed() {
  paginate();
  t->document()->setModified(true);
}
void para(std::function<void(QTextBlockFormat &)> fn) {
  QTextBlockFormat b;
  fn(b);
  t->textCursor().mergeBlockFormat(b);
}
void style(int level) {
  auto c = t->textCursor();
  c.beginEditBlock();
  if (!c.hasSelection())
    c.select(QTextCursor::BlockUnderCursor);
  QTextCharFormat f;
  f.setFontFamily("Liberation Sans");
  f.setFontPointSize(level == 1 ? 23 : level == 2 ? 17 : 11);
  f.setFontWeight(level ? QFont::DemiBold : QFont::Normal);
  f.setForeground(level ? ink : QColor("#202020"));
  QTextBlockFormat b;
  b.setHeadingLevel(level);
  b.setTopMargin(level ? 15 : 0);
  b.setBottomMargin(8);
  c.mergeBlockFormat(b);
  c.setCharFormat(f);
  c.endEditBlock();
  t->setTextCursor(c);
}
void findReplace() {
  QDialog d(w);
  d.setWindowTitle("Find and Replace");
  QFormLayout l(&d);
  QLineEdit q, r;
  QCheckBox all("Replace All");
  l.addRow("Find", &q);
  l.addRow("Replace with", &r);
  l.addRow(&all);
  QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  l.addRow(&buttons);
  QObject::connect(&buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  QObject::connect(&buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  if (!d.exec() || q.text().isEmpty())
    return;
  QTextCursor c(t->document());
  c.beginEditBlock();
  int count = 0;
  do {
    auto found = t->document()->find(q.text(), c);
    if (found.isNull())
      break;
    found.insertText(r.text());
    c.setPosition(found.position());
    count++;
  } while (all.isChecked());
  c.endEditBlock();
  t->setTextCursor(c);
  w->statusBar()->showMessage(QString("Replacements: %1").arg(count), 3000);
}
void draw() {
  QDialog d(w);
  d.setWindowTitle("Freehand Drawing");
  QVBoxLayout box(&d);
  struct Pad : QWidget {
    QImage image{640, 300, QImage::Format_ARGB32};
    QPoint last;
    QColor color{Qt::blue};
    int size = 3;
    Pad() {
      setFixedSize(image.size());
      image.fill(Qt::transparent);
    }
    void paintEvent(QPaintEvent *) override {
      QPainter p(this);
      p.fillRect(rect(), Qt::white);
      p.drawImage(0, 0, image);
    }
    void mousePressEvent(QMouseEvent *e) override { last = e->pos(); }
    void mouseMoveEvent(QMouseEvent *e) override {
      QPainter p(&image);
      p.setRenderHint(QPainter::Antialiasing);
      p.setPen(QPen(color, size, Qt::SolidLine, Qt::RoundCap));
      p.drawLine(last, e->pos());
      last = e->pos();
      update();
    }
  } pad;
  box.addWidget(&pad);
  QToolBar bar;
  box.addWidget(&bar);
  bar.addAction("Color", [&] {
    auto c = QColorDialog::getColor(pad.color, &d);
    if (c.isValid())
      pad.color = c;
  });
  bar.addAction("Clear", [&] {
    pad.image.fill(transparent);
    pad.update();
  });
  QSpinBox size;
  size.setRange(1, 32);
  size.setValue(3);
  bar.addWidget(&size);
  QObject::connect(&size, qOverload<int>(&QSpinBox::valueChanged),
                   [&](int n) { pad.size = n; });
  bar.addAction("Insert", [&] { d.accept(); });
  if (d.exec())
    insertImage(pad.image);
}
void table() {
  bool ok;
  int r = QInputDialog::getInt(w, "Table", "Rows", 3, 1, 100, 1, &ok);
  if (!ok)
    return;
  int n = QInputDialog::getInt(w, "Table", "Columns", 3, 1, 20, 1, &ok);
  if (!ok)
    return;
  QTextTableFormat fmt;
  fmt.setCellPadding(6);
  fmt.setCellSpacing(0);
  fmt.setBorder(.7);
  fmt.setBorderBrush(QColor("#8696aa"));
  fmt.setWidth(QTextLength(QTextLength::PercentageLength, 100));
  t->textCursor().insertTable(r, n, fmt);
}
void link() {
  auto url = QInputDialog::getText(w, "Link", "Web or email address");
  if (url.isEmpty())
    return;
  auto c = t->textCursor();
  auto name = c.hasSelection() ? c.selectedText() : url;
  QTextCharFormat f;
  f.setAnchor(true);
  f.setAnchorHref(url);
  f.setForeground(ink);
  f.setFontUnderline(true);
  c.insertText(name, f);
}
void breaks() {
  auto c = t->textCursor();
  c.insertBlock();
  QTextBlockFormat b;
  b.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
  c.setBlockFormat(b);
  t->setTextCursor(c);
}
QHBoxLayout *row, *groupRow;
QGridLayout *grid;
int col;
QWidget *tab(QString name) {
  tabs->addTab(name);
  auto scroll = new QScrollArea;
  scroll->setFrameShape(QFrame::NoFrame);
  scroll->setWidgetResizable(true);
  auto panel = new QWidget;
  panel->setObjectName("panel");
  row = new QHBoxLayout(panel);
  row->setContentsMargins(5, 1, 5, 1);
  row->setSpacing(0);
  row->setAlignment(AlignLeft);
  scroll->setWidget(panel);
  ribbons->addWidget(scroll);
  return panel;
}
void group(QString name) {
  auto outer = new QWidget;
  auto l = new QVBoxLayout(outer);
  l->setContentsMargins(8, 4, 8, 1);
  l->setSpacing(1);
  auto cap = new QLabel(name);
  cap->setObjectName("caption");
  cap->setAlignment(AlignCenter);
  groupRow = new QHBoxLayout;
  groupRow->setSpacing(2);
  l->addLayout(groupRow, 1);
  l->addWidget(cap);
  row->addWidget(outer);
  auto sep = new QFrame;
  sep->setObjectName("divider");
  sep->setFixedWidth(1);
  row->addWidget(sep);
  grid = nullptr;
  col = 0;
}
QToolButton *tool(QString label, QString id, Fn fn, int mode = 1,
                  QString color = "#235eac") {
  auto b = new QToolButton;
  b->setText(label);
  b->setToolTip(label);
  b->setFocusPolicy(NoFocus);
  if (!id.isEmpty())
    b->setIcon(icon(id, color));
  int sz = mode == 1 ? 30 : 18;
  b->setIconSize({sz, sz});
  b->setToolButtonStyle(mode == 1   ? ToolButtonTextUnderIcon
                        : mode == 2 ? ToolButtonTextBesideIcon
                                    : ToolButtonIconOnly);
  QObject::connect(b, &QToolButton::clicked, [fn] { fn(); });
  commands[label] = fn;
  if (mode == 1) {
    groupRow->addWidget(b);
    b->setFixedHeight(63);
    grid = nullptr;
  } else if (mode >= 0) {
    if (!grid) {
      grid = new QGridLayout;
      grid->setSpacing(1);
      groupRow->addLayout(grid);
      col = 0;
    }
    grid->addWidget(b, col % 2, col / 2);
    col++;
    b->setFixedHeight(29);
    if (!mode)
      b->setFixedWidth(29);
  }
  return b;
}
Fn op(int n) {
  return [n] { action(n); };
}
void home() {
  tab("Home");
  group("Clipboard");
  tool("Paste", "clipboard-paste", [] { t->paste(); }, 1, "#bc7919");
  tool("Cut", "scissors", [] { t->cut(); }, 0);
  tool("Copy", "copy", [] { t->copy(); }, 0);
  tool(
      "Copy Formatting", "paintbrush", [] { copied = t->currentCharFormat(); },
      0, "#ba7212");
  tool(
      "Apply Formatting", "brush",
      [] {
        if (!copied.isEmpty())
          t->setCurrentCharFormat(copied);
      },
      0, "#ba7212");
  group("Font");
  auto stack = new QVBoxLayout;
  stack->setSpacing(1);
  groupRow->addLayout(stack);
  auto top = new QHBoxLayout;
  stack->addLayout(top);
  top->addWidget(fontBox);
  fontBox->setFixedWidth(155);
  top->addWidget(points);
  top->addWidget(
      tool("Increase Font Size", "zoom-in", [] { points->stepUp(); }, -1));
  top->addWidget(
      tool("Decrease Font Size", "zoom-out", [] { points->stepDown(); }, -1));
  top->addWidget(tool(
      "Clear Formatting", "eraser", [] { t->setCurrentCharFormat({}); }, -1,
      "#ad4379"));
  auto bottom = new QHBoxLayout;
  stack->addLayout(bottom);
  for (int i = 0; i < 3; i++) {
    auto b = tool(QStringList{"Bold", "Italic", "Underline"}[i],
                  QStringList{"bold", "italic", "underline"}[i], op(8 + i), -1,
                  "#222933");
    b->setCheckable(true);
    toggles << b;
    bottom->addWidget(b);
  }
  bottom->addWidget(tool(
      "Strikethrough", "strikethrough",
      [] {
        QTextCharFormat f;
        f.setFontStrikeOut(!t->currentCharFormat().fontStrikeOut());
        t->mergeCurrentCharFormat(f);
      },
      -1, "#27384a"));
  for (auto v :
       {QTextCharFormat::AlignSubScript, QTextCharFormat::AlignSuperScript}) {
    bool sub = v == QTextCharFormat::AlignSubScript;
    bottom->addWidget(tool(
        sub ? "Subscript" : "Superscript", sub ? "subscript" : "superscript",
        [v] {
          QTextCharFormat f;
          f.setVerticalAlignment(t->currentCharFormat().verticalAlignment() == v
                                     ? QTextCharFormat::AlignNormal
                                     : v);
          t->mergeCurrentCharFormat(f);
        },
        -1));
  }
  bottom->addWidget(tool(
      "Highlight", "highlighter",
      [] {
        auto c = QColorDialog::getColor(yellow, w);
        if (c.isValid())
          t->setTextBackgroundColor(c);
      },
      -1, "#c69100"));
  bottom->addWidget(tool("Font Color", "baseline", op(11), -1, "#d42e38"));
  group("Paragraph");
  for (int i = 0; i < 4; i++) {
    if (i < 2)
      tool(i ? "Numbering" : "Bullets", i ? "list-ordered" : "list", op(16 + i),
           0);
    else
      tool(
          i == 2 ? "Decrease Indent" : "Increase Indent",
          i == 2 ? "indent-decrease" : "indent-increase",
          [i] {
            int n = t->textCursor().blockFormat().indent();
            para([=](auto &b) { b.setIndent(qMax(0, n + (i == 2 ? -1 : 1))); });
          },
          0);
    tool(QStringList{"Align Left", "Center", "Align Right", "Justify"}[i],
         QStringList{"align-left", "align-center", "align-right",
                     "align-justify"}[i],
         op(12 + i), 0, "#27384a");
  }
  tool(
      "Show Formatting Marks", "pilcrow",
      [] {
        auto d = t->document();
        auto o = d->defaultTextOption();
        o.setFlags(o.flags() ^ QTextOption::ShowTabsAndSpaces ^
                   QTextOption::ShowLineAndParagraphSeparators);
        d->setDefaultTextOption(o);
      },
      0);
  tool(
      "Line Spacing", "arrow-up-down",
      [] {
        auto v = QInputDialog::getItem(w, "Spacing", "Line spacing",
                                       {"1", "1.15", "1.5", "2", "2.5", "3"}, 1,
                                       false);
        if (!v.isEmpty())
          para([=](auto &b) {
            b.setLineHeight(v.toDouble() * 100,
                            QTextBlockFormat::ProportionalHeight);
          });
      },
      0);
  group("Styles");
  for (int i = 0; i < 3; i++) {
    QString name = QStringList{"Normal", "Heading 1", "Heading 2"}[i];
    auto b = tool(name, "", [i] { style(i); }, 1);
    b->setToolButtonStyle(ToolButtonTextOnly);
    b->setStyleSheet(
        QString("QToolButton{border:1px solid "
                "#d7dce4;background:white;color:%1;font-size:%2px;padding:5px}"
                "QToolButton:hover{border:2px solid #296bc3}")
            .arg(i ? "#225996" : "#20252c")
            .arg(i == 1 ? 21
                 : i    ? 17
                        : 14));
  }
  group("Editing");
  tool("Find", "search", op(7), 2);
  tool("Replace", "replace", findReplace, 2);
  group("Review");
  tool("Word Count", "chart-column", [] {
    QMessageBox::information(
        w, "Word Count",
        status->text() +
            QString("\nParagraphs: %1").arg(t->document()->blockCount()));
  });
}
void refreshOutline() {
  outline->clear();
  for (auto b = t->document()->begin(); b.isValid(); b = b.next()) {
    int level = b.blockFormat().headingLevel();
    if (level && b.text().size()) {
      auto item = new QListWidgetItem(QString((level - 1) * 3, ' ') + b.text(),
                                      outline);
      item->setData(UserRole, b.position());
    }
  }
}
void navigation() {
  refreshOutline();
  dock->setVisible(!dock->isVisible());
}
void note(QString prefix) {
  QString text = QInputDialog::getMultiLineText(w, prefix, "Text");
  if (text.isEmpty())
    return;
  auto c = t->textCursor();
  c.setPosition(c.selectionEnd());
  QTextCharFormat f;
  f.setBackground(QColor("#fff0b9"));
  f.setForeground(QColor("#784719"));
  c.insertText(" [" + prefix + " — " + text + "] ", f);
}
void pages() {
  tab("File");
  group("Document");
  for (int i = 0; i < 5; i++)
    tool(labels[i],
         QStringList{"file-plus-2", "folder-open", "save", "file-down",
                     "printer"}[i],
         op(i));
  group("Start");
  tool("Recent", "files", op(220));
  tool("Templates", "layout-template", op(221));
  group("Publish");
  tool("Print Preview", "file-search", preview);
  tool("Export PDF", "file-output", pdf, 1, "#c5413e");
  group("Info");
  tool("File Location", "info", [] {
    QMessageBox::information(w, "Document",
                             path.isEmpty() ? "Not yet saved as HTML" : path);
  });
  home();
  tab("Insert");
  group("Pages");
  tool("Page Break", "rows-2", breaks);
  group("Table");
  tool("Table", "table-2", table);
  for (int i = 0; i < 4; i++)
    tool(
        QStringList{"Insert Row", "Insert Column", "Delete Row",
                    "Delete Column"}[i],
        QStringList{"rows-3", "columns-3", "rows-2", "columns-2"}[i],
        [i] {
          auto c = t->textCursor();
          auto table = c.currentTable();
          if (!table) {
            w->statusBar()->showMessage("Place the cursor inside a table.",
                                        3000);
            return;
          }
          auto cell = table->cellAt(c);
          int r = cell.row(), n = cell.column();
          if (i == 0)
            table->insertRows(r + 1, 1);
          if (i == 1)
            table->insertColumns(n + 1, 1);
          if (i == 2)
            table->removeRows(r, 1);
          if (i == 3)
            table->removeColumns(n, 1);
        },
        2);
  group("Illustrations");
  tool("Pictures", "image", [] {
    auto s = QFileDialog::getOpenFileName(
        w, "Select Picture", {}, "Pictures (*.png *.jpg *.jpeg *.bmp)");
    if (!s.isEmpty())
      insertImage(QImage(s));
  });
  tool("Sketch", "pencil", draw);
  group("Link");
  tool("Link", "link", link);
  group("Header & Footer");
  for (int i : {0, 1})
    tool(i ? "Footer" : "Header", i ? "panel-bottom" : "panel-top", [i] {
      auto &v = i ? footer : header;
      bool ok;
      auto s = QInputDialog::getText(w, i ? "Footer" : "Header", "Text",
                                     QLineEdit::Normal, v, &ok);
      if (ok) {
        v = s;
        changed();
      }
    });
  tool("Page Number", "hash", [] {
    numbers = !numbers;
    changed();
  });
  group("Text");
  tool("Date", "calendar-days", [] {
    t->insertPlainText(
        QLocale("en_US").toString(QDate::currentDate(), "MMMM d, yyyy"));
  });
  tool("Symbol", "omega", [] {
    t->insertPlainText(QInputDialog::getItem(w, "Symbol", "Select",
                                             {"©", "®", "™", "€", "°", "±", "≠",
                                              "≤", "≥", "∞", "√", "∑", "π", "α",
                                              "β", "Δ", "✓", "→", "•", "—"},
                                             0, false));
  });
  tab("Draw");
  group("Ink");
  tool("Freehand Drawing", "pencil", draw);
  tool("Highlight", "highlighter", commands["Highlight"]);
  tool("Font Color", "baseline", op(11));
  tab("Design");
  group("Heading Colors");
  for (QString color :
       {"#175598", "#00776e", "#933461", "#6d459b", "#363636"}) {
    tool(
        QMap<QString, QString>{{"#175598", "Blue"},
                               {"#00776e", "Green"},
                               {"#933461", "Burgundy"},
                               {"#6d459b", "Purple"},
                               {"#363636", "Graphite"}}[color],
        "palette",
        [color] {
          ink = QColor(color);
          auto cursor = t->textCursor();
          cursor.beginEditBlock();
          for (auto b = t->document()->begin(); b.isValid(); b = b.next())
            if (b.blockFormat().headingLevel()) {
              QTextCursor c(b);
              c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
              QTextCharFormat f;
              f.setForeground(ink);
              c.mergeCharFormat(f);
            }
          cursor.endEditBlock();
        },
        1, color);
  }
  group("Paragraph Styles");
  tool("Normal", "type", [] { style(0); });
  tool("Heading 1", "heading-1", [] { style(1); });
  tool("Heading 2", "heading-2", [] { style(2); });
  tab("Layout");
  group("Page Setup");
  tool("Margin", "square-dashed", [] {
    bool ok;
    double m = QInputDialog::getDouble(w, "Margin", "All sides (cm)",
                                       margin * 2.54 / 96, 0.65, 5, 2, &ok);
    if (ok) {
      margin = qRound(m * 96 / 2.54);
      changed();
    }
  });
  tool("Orientation", "gallery-horizontal", [] {
    paper.transpose();
    changed();
  });
  tool("Size", "file", [] {
    auto choice = QInputDialog::getItem(
        w, "Paper", "Size", {"A4", "Letter", "Legal", "F4"}, 0, false);
    if (choice.isEmpty())
      return;
    bool wide = paper.width() > paper.height();
    paper = QMap<QString, QSize>{{"A4", {794, 1123}},
                                 {"Letter", {816, 1056}},
                                 {"Legal", {816, 1344}},
                                 {"F4", {794, 1247}}}[choice];
    if (wide)
      paper.transpose();
    changed();
  });
  tool("Page Break", "rows-2", breaks);
  group("Paragraph");
  for (auto label : {"Decrease Indent", "Increase Indent", "Line Spacing"})
    tool(label, "arrow-up-down", commands[label]);
  for (int i : {0, 1})
    tool(i ? "Space After" : "Space Before", i ? "panel-bottom" : "panel-top",
         [i] {
           bool ok;
           int n = QInputDialog::getInt(w, "Paragraph", "Spacing (pt)", 6, 0,
                                        144, 1, &ok);
           if (ok)
             para([=](auto &b) {
               if (i)
                 b.setBottomMargin(n * 4. / 3);
               else
                 b.setTopMargin(n * 4. / 3);
             });
         });
  tab("References");
  group("Table of Contents");
  tool("Table of Contents", "list-tree", [] {
    refreshOutline();
    if (!outline->count()) {
      QMessageBox::information(w, "Table of Contents",
                               "Apply Heading 1 or Heading 2 first.");
      return;
    }
    QString s = "Table of Contents\n";
    for (int i = 0; i < outline->count(); i++)
      s += outline->item(i)->text() + "\n";
    t->insertPlainText(s);
  });
  tool("Navigation", "panel-left", navigation);
  group("Notes");
  tool("Citation", "text-quote", [] { note("Source"); });
  tool("Caption", "letter-text", [] { note("Caption"); });
  tab("Mailings");
  group("Mail Merge");
  tool("Name Field", "at-sign", [] { t->insertPlainText("{{name}}"); });
  tool("Merge Names", "mail", [] { action(201); });
  tab("Review");
  group("Proofing");
  tool("Spelling", "spell-check", op(210));
  tool("Compare", "files", op(212));
  tool("Set Baseline", "bookmark", [] {
    baseline = t->toPlainText();
    w->statusBar()->showMessage("Comparison baseline updated for this session.",
                                3000);
  });
  tool("Word Count", "chart-column", commands["Word Count"]);
  tool("Find", "search", op(7));
  tool("Replace", "replace", findReplace);
  group("Annotations");
  tool("Inline Comment", "message-square-text", [] { note("Comment"); });
  tool("Find Comment", "text-search", [] {
    if (!t->find("[Comment")) {
      t->moveCursor(QTextCursor::Start);
      t->find("[Comment");
    }
  });
  group("Change Case");
  for (int i : {0, 1})
    tool(i ? "lowercase" : "UPPERCASE", i ? "case-lower" : "case-upper", [i] {
      auto c = t->textCursor();
      if (c.hasSelection())
        c.insertText(i ? c.selectedText().toLower()
                       : c.selectedText().toUpper());
    });
  tab("View");
  group("Mode");
  tool("Focus", "book-open", [] {
    ribbons->hide();
    ruler->hide();
    w->showFullScreen();
    w->statusBar()->showMessage("Press Esc to exit Focus mode.", 4000);
  });
  tool("Print Preview", "file-search", preview);
  group("Show");
  tool("Ruler", "ruler", [] { ruler->setVisible(!ruler->isVisible()); });
  tool("Navigation", "panel-left", navigation);
  tool("Collapse Ribbon", "chevron-up", [] { ribbons->hide(); });
  group("Zoom");
  tool("100%", "search", [] { zoom->setValue(100); });
  tool("Page Width", "move-horizontal", [] {
    zoom->setValue(view->viewport()->width() * 100 / (paper.width() + 40));
  });
  tool("One Page", "file", [] {
    zoom->setValue(view->viewport()->height() * 100 / (paper.height() + 42));
  });
  group("Window");
  tool("Full Screen", "maximize-2", [] {
    if (w->isFullScreen())
      w->showNormal();
    else
      w->showFullScreen();
  });
}
extern "C" int run(const char *file) {
  int argc = 1;
  char arg[] = "lembar";
  char *argv[] = {arg, nullptr};
  QApplication app(argc, argv);
  app.setStyle("Fusion");
  app.setPalette(app.style()->standardPalette());
  app.setFont(QFont("Liberation Sans", 10));
  ::Window window;
  w = &window;
  w->resize(1380, 910);
  w->setWindowIcon(icon("file-pen-line"));
  auto base = new QWidget;
  w->setCentralWidget(base);
  auto layout = new QVBoxLayout(base);
  layout->setSpacing(0);
  layout->setContentsMargins(0, 0, 0, 0);
  auto top = new QWidget;
  top->setObjectName("top");
  auto bar = new QHBoxLayout(top);
  bar->setContentsMargins(14, 6, 14, 6);
  bar->setSpacing(5);
  layout->addWidget(top);
  auto logo = new QLabel(" L ");
  logo->setObjectName("logo");
  bar->addWidget(logo);
  autosave = new QCheckBox("AutoSave");
  autosave->setToolTip("Save HTML every 30 seconds");
  bar->addWidget(autosave);
  for (int i : {2, 5, 6})
    bar->addWidget(tool(QStringList{"Save", "Undo", "Redo"}[i == 2 ? 0 : i - 4],
                        i == 2   ? "save"
                        : i == 5 ? "undo-2"
                                 : "redo-2",
                        op(i), -1, "#ffffff"));
  title = new QLabel;
  title->setTextFormat(PlainText);
  title->setMaximumWidth(215);
  bar->addSpacing(10);
  bar->addWidget(title);
  bar->addStretch();
  search = new QLineEdit;
  search->setObjectName("search");
  search->setPlaceholderText("Search commands or text   (Alt+Q)");
  search->addAction(icon("search"), QLineEdit::LeadingPosition);
  search->setMaximumWidth(440);
  search->setMinimumWidth(180);
  bar->addWidget(search, 4);
  bar->addStretch(2);
  auto badge = new QLabel(" LM ");
  badge->setObjectName("badge");
  bar->addWidget(badge);
  auto line = new QHBoxLayout;
  line->setContentsMargins(8, 2, 12, 1);
  layout->addLayout(line);
  tabs = new QTabBar;
  tabs->setDrawBase(false);
  tabs->setExpanding(false);
  line->addWidget(tabs, 1);
  ribbons = new QStackedWidget;
  ribbons->setFixedHeight(106);
  layout->addWidget(ribbons);
  ruler = new Ruler;
  ruler->setFixedHeight(25);
  layout->addWidget(ruler);
  view = new QGraphicsView;
  view->setFrameShape(QFrame::NoFrame);
  view->setBackgroundBrush(QColor("#e9ebef"));
  view->setAlignment(AlignHCenter | AlignTop);
  layout->addWidget(view, 1);
  auto scene = new QGraphicsScene(view);
  view->setScene(scene);
  t = new Editor;
  t->setFont(QFont("Liberation Sans", 11));
  t->setFrameShape(QFrame::NoFrame);
  t->setLineWrapMode(QTextEdit::FixedPixelWidth);
  t->setLineWrapColumnOrWidth(paper.width());
  t->setVerticalScrollBarPolicy(ScrollBarAlwaysOff);
  t->setHorizontalScrollBarPolicy(ScrollBarAlwaysOff);
  auto proxy = scene->addWidget(t);
  proxy->setPos(0, 0);
  dock = new QDockWidget("Navigation", w);
  outline = new QListWidget;
  dock->setWidget(outline);
  w->addDockWidget(LeftDockWidgetArea, dock);
  dock->hide();
  QObject::connect(outline, &QListWidget::itemClicked, [](QListWidgetItem *i) {
    QTextCursor c(t->document());
    c.setPosition(
        qMin(t->document()->characterCount() - 1, i->data(UserRole).toInt()));
    t->setTextCursor(c);
    t->setFocus();
  });
  fontBox = new QFontComboBox;
  fontBox->setCurrentFont(t->font());
  points = new QSpinBox;
  points->setRange(6, 144);
  points->setValue(11);
  pageLabel = new QLabel;
  status = new QLabel;
  percent = new QLabel("100%");
  percent->setMinimumWidth(44);
  auto sb = w->statusBar();
  sb->setSizeGripEnabled(false);
  sb->addWidget(pageLabel);
  sb->addWidget(status);
  sb->addPermanentWidget(tool("Navigation Pane", "panel-left", navigation, -1));
  sb->addPermanentWidget(tool("Preview", "book-open", preview, -1));
  sb->addPermanentWidget(tool("Zoom Out", "minus", op(19), -1));
  zoom = new QSlider(Horizontal);
  zoom->setRange(25, 250);
  zoom->setValue(100);
  zoom->setFixedWidth(145);
  sb->addPermanentWidget(zoom);
  sb->addPermanentWidget(tool("Zoom In", "plus", op(20), -1));
  sb->addPermanentWidget(percent);
  app.setStyleSheet(R"css(
 QMainWindow{background:#f4f6fa} QWidget{color:#202733}
 #top{background:#20549d} #top QLabel,#top QCheckBox{color:white;padding:3px}
 #top #logo{background:#10387a;border-radius:4px;font-size:20px;font-weight:bold}
 #top #badge{background:#c9dafa;color:#173c6a;border-radius:14px;font-weight:bold;min-height:22px}
 #search{background:#edf3fc;border:none;border-radius:5px;padding:6px 12px;color:#152d4c}
 QTabBar::tab{background:transparent;padding:8px 12px;border-bottom:3px solid transparent}
 QTabBar::tab:selected{border-bottom-color:#215fa8;color:#144887;font-weight:bold}
 QTabBar::tab:hover{background:#e0e9f6}
 #panel{background:white;border-radius:7px} #divider{background:#e0e3e9;margin:8px 0px}
 #caption{color:#485363;font-size:12px;padding:1px}
 QToolButton{background:transparent;border:1px solid transparent;border-radius:4px;padding:3px}
 QToolButton:hover,QToolButton:checked{background:#e2ecfb;border-color:#adcaed}
 #top QToolButton:hover{background:#426eb1}
 QComboBox,QSpinBox{background:white;border:1px solid #c0c7d0;padding:4px;border-radius:3px}
 QTextEdit{background:white;color:#202020;selection-background-color:#accff6;selection-color:black}
 QStatusBar{background:#f5f6f9;border-top:1px solid #d4dbe6}
 QStatusBar::item{border:none} QStatusBar QLabel{padding:0 10px;font-size:12px}
 QSlider::groove:horizontal{height:2px;background:#8593a6}
 QSlider::handle:horizontal{width:6px;margin:-6px 0;background:#3164a2;border-radius:2px}
 QScrollBar:horizontal{height:9px} QScrollBar:vertical{width:13px}
 )css");
  setup(file);
  action(98);
  pages();
  tabs->setCurrentIndex(1);
  ribbons->setCurrentIndex(1);
  auto comment =
      tool("Comment", "message-square-text", commands["Inline Comment"], -1);
  comment->setToolButtonStyle(ToolButtonTextBesideIcon);
  line->addWidget(comment);
  auto exportBtn = tool("Export PDF", "file-down", pdf, -1, "white");
  exportBtn->setToolButtonStyle(ToolButtonTextBesideIcon);
  exportBtn->setStyleSheet("background:#2158a1;color:white;padding:4px 10px;");
  line->addWidget(exportBtn);
  line->addWidget(tool(
      "Show or Hide Ribbon", "chevron-down",
      [] { ribbons->setVisible(!ribbons->isVisible()); }, -1));
  QObject::connect(tabs, &QTabBar::currentChanged, [](int n) {
    ribbons->setCurrentIndex(n);
    ribbons->show();
  });
  QObject::connect(tabs, &QTabBar::tabBarClicked, [](int) { ribbons->show(); });
  auto complete = new QCompleter(commands.keys(), search);
  complete->setCaseSensitivity(CaseInsensitive);
  complete->setFilterMode(MatchContains);
  search->setCompleter(complete);
  QObject::connect(search, &QLineEdit::returnPressed, [] {
    auto q = search->text().trimmed();
    if (q.isEmpty())
      return;
    t->setFocus();
    for (auto name : commands.keys())
      if (!q.compare(name, CaseInsensitive)) {
        commands[name]();
        return;
      }
    if (!t->find(q)) {
      t->moveCursor(QTextCursor::Start);
      if (!t->find(q))
        w->statusBar()->showMessage("No matches found", 2500);
    }
  });
  auto shortcut = [](QString key, Fn f) {
    QObject::connect(new QShortcut(QKeySequence(key), w), &QShortcut::activated,
                     f);
  };
  shortcut("Esc", [] {
    if (w->isFullScreen()) {
      w->showNormal();
      ribbons->show();
      ruler->show();
    }
  });
  shortcut("Alt+Q", [] {
    search->setFocus();
    search->selectAll();
  });
  shortcut("Ctrl+H", findReplace);
  shortcut("Ctrl+K", link);
  shortcut("Ctrl+Return", breaks);
  shortcut("Ctrl+Alt+M", commands["Comment"]);
  shortcut("F11", commands["Full Screen"]);
  shortcut("Ctrl+F1", commands["Show or Hide Ribbon"]);
  QObject::connect(zoom, &QSlider::valueChanged, [](int n) {
    view->setTransform(QTransform::fromScale(n / 100., n / 100.));
    percent->setText(QString::number(n) + "%");
    ruler->update();
  });
  QObject::connect(view->horizontalScrollBar(), &QScrollBar::valueChanged,
                   [] { ruler->update(); });
  QObject::connect(t, &QTextEdit::cursorPositionChanged, [] {
    pageInfo();
    view->ensureVisible(QRectF(t->cursorRect()), 24, 32);
  });
  QObject::connect(t, &QTextEdit::textChanged, [] {
    action(98);
    paginate();
    if (dock->isVisible())
      refreshOutline();
  });
  QObject::connect(t->document(), &QTextDocument::modificationChanged, w,
                   &QWidget::setWindowModified);
  QObject::connect(fontBox, &QFontComboBox::currentFontChanged, [](QFont f) {
    t->setFontFamily(f.family());
    t->setFocus();
  });
  QObject::connect(points, qOverload<int>(&QSpinBox::valueChanged),
                   [](int n) { t->setFontPointSize(n); });
  auto sync = [](QTextCharFormat f) {
    QSignalBlocker x(fontBox), y(points);
    fontBox->setCurrentFont(f.font());
    points->setValue(f.font().pointSize());
    toggles[0]->setChecked(f.fontWeight() >= QFont::Bold);
    toggles[1]->setChecked(f.fontItalic());
    toggles[2]->setChecked(f.fontUnderline());
  };
  QObject::connect(t, &QTextEdit::currentCharFormatChanged, sync);
  sync(t->currentCharFormat());
  QTimer timer;
  QObject::connect(&timer, &QTimer::timeout, [] {
    if (autosave->isChecked() && !path.isEmpty() &&
        t->document()->isModified() && !QApplication::activeModalWidget())
      action(2);
  });
  timer.start(30000);
  QObject::connect(autosave, &QCheckBox::clicked, [](bool on) {
    if (on && path.isEmpty()) {
      action(2);
      if (path.isEmpty())
        autosave->setChecked(false);
    }
  });
  w->show();
  paginate();
  t->setFocus();
  app.processEvents();
  view->verticalScrollBar()->setValue(0);
#ifdef LEMBAR_TEST
  app.processEvents();
  w->grab().save("preview.png");
  tabs->setCurrentIndex(2);
  app.processEvents();
  w->grab().save("insert.png");
  if (icon("save").isNull())
    return 7;
  if (!status->text().size() || status->text().startsWith("0 "))
    return 5;
  for (int i = 0; i < tabs->count(); ++i) {
    tabs->setCurrentIndex(i);
    app.processEvents();
  }
  tabs->setCurrentIndex(1);
  t->setFocus();
  app.processEvents();
  t->setPlainText("Test");
  t->selectAll();
  t->setFontWeight(QFont::Normal);
  t->selectAll();
  QKeyEvent key(QEvent::KeyPress, Key_B, ControlModifier);
  QApplication::sendEvent(view->viewport(), &key);
  app.processEvents();
  qDebug() << "Ctrl B" << t->fontWeight();
  if (t->fontWeight() < QFont::Bold)
    return 6;
  header = "Notes";
  numbers = true;
  paper.transpose();
  margin = 42;
  auto before = metadata();
  resetLayout(before);
  if (metadata() != before || !numbers || header != "Notes")
    return 3;
  resetLayout();
  QString longText;
  for (int i = 0; i < 170; i++)
    longText += "A long paragraph for pagination testing.\n";
  t->setPlainText(longText);
  app.processEvents();
  if (t->document()->pageCount() < 3)
    return 4;
  t->setPlainText("Hello");
  t->moveCursor(QTextCursor::End);
  breaks();
  t->insertPlainText("World");
  app.processEvents();
  paginate();
  qDebug() << t->document()->pageCount() << t->size()
           << t->document()->pageSize();
  QPrinter p(QPrinter::HighResolution);
  p.setOutputFormat(QPrinter::PdfFormat);
  p.setOutputFileName("test-pages.pdf");
  configure(p);
  printDoc(&p);
  return t->document()->pageCount() == 2 ? 0 : 1;
#endif
  return app.exec();
}
