#pragma once
#include "canvas.h"
#include "dialogs.h"

namespace Lettering {
// Keep the document as plain text with local formatting ranges. No HTML or URLs.
inline QJsonArray save(const QTextDocument &doc){
  QJsonArray ranges;
  for(auto b=doc.begin();b.isValid();b=b.next()){
    int alignment=int(b.blockFormat().alignment()&Qt::AlignHorizontal_Mask);
    for(auto it=b.begin();!it.atEnd();++it){
      auto r=it.fragment();
      auto f=r.charFormat().font().resolve(doc.defaultFont());
      ranges.append(QJsonArray{r.position(),r.length(),f.family(),f.pixelSize(),f.bold(),f.italic(),f.underline(),alignment});
    }
  }
  return ranges;
}
inline void load(QTextDocument &doc,const Mark &m,QFont base){
  doc.setDocumentMargin(0);
  doc.setDefaultFont(base);
  doc.setPlainText(m.text);
  QTextCursor cursor(&doc);
  for(auto entry:m.rich){
    const auto r=entry.toArray();
    if(r.size()!=8) continue;
    int start=r[0].toInt(),length=r[1].toInt();
    if(start<0 || start>=doc.characterCount() || length<0)continue;
    int end=start+qMin(length,doc.characterCount()-1-start);
    cursor.setPosition(start);
    cursor.setPosition(end,QTextCursor::KeepAnchor);
    QFont f=base;
    if(!r[2].toString().isEmpty()) f.setFamily(r[2].toString().left(160));
    f.setPixelSize(qBound(6,r[3].toInt(22),240));
    f.setBold(r[4].toBool());f.setItalic(r[5].toBool());f.setUnderline(r[6].toBool());
    QTextCharFormat fmt;fmt.setFont(f);
    cursor.setCharFormat(fmt);
    QTextBlockFormat block;
    int a=r[7].toInt();
    block.setAlignment(a==Qt::AlignRight?Qt::AlignRight:a==Qt::AlignHCenter?Qt::AlignHCenter:Qt::AlignLeft);
    cursor.mergeBlockFormat(block);
  }
  if(m.rich.isEmpty() && m.type==Bubble){
    cursor.select(QTextCursor::Document);
    QTextBlockFormat b;b.setAlignment(Qt::AlignHCenter);cursor.mergeBlockFormat(b);
  }
}
inline void paint(QPainter &p,const Mark &m,QRectF rect,QFont font){
  QTextDocument doc;
  load(doc,m,font);
  auto r=rect.adjusted(6,4,-6,-4);
  if(r.isEmpty())return;
  doc.setTextWidth(r.width());
  auto size=doc.size();
  double scale=qMin(1.,qMin(r.width()/qMax(1.,size.width()),r.height()/qMax(1.,size.height())));
  QAbstractTextDocumentLayout::PaintContext ctx;
  ctx.palette.setColor(QPalette::Text,p.pen().color());
  p.save();
  p.setClipRect(r,Qt::IntersectClip);
  p.translate(r.center().x()-size.width()*scale/2,r.center().y()-size.height()*scale/2);
  p.scale(scale,scale);
  doc.documentLayout()->draw(&p,ctx);
  p.restore();
}
inline bool edit(QWidget *owner,Mark &m,QFont base){
  QDialog d(owner);
  auto root=Dialogs::root(d,m.type==Bubble?"Bocadillo":"Texto",650,386);
  auto row=new QHBoxLayout;
  root->addLayout(row);
  QFontComboBox family;
  family.setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
  family.setAccessibleName("Fuente");
  row->addWidget(&family,1);
  QSpinBox size;size.setRange(6,240);size.setSuffix(" px");size.setKeyboardTracking(false);
  size.setAccessibleName("Tamaño del texto");row->addWidget(&size);
  QTextEdit text;
  text.setAcceptRichText(false);
  text.setAccessibleName("Texto de la anotación");
  text.setPlaceholderText("Escribe aquí…");
  load(*text.document(),m,base);
  if(m.text.isEmpty() && !m.rich.isEmpty()){
    auto sample=m;sample.text="a";
    auto run=m.rich.at(0).toArray();
    if(run.size()==8){
      run[0]=0;run[1]=1;sample.rich=QJsonArray{QJsonValue(run)};
      load(*text.document(),sample,base);
      auto cursor=text.textCursor();cursor.select(QTextCursor::Document);
      auto fmt=cursor.charFormat();cursor.removeSelectedText();
      text.setTextCursor(cursor);text.setCurrentCharFormat(fmt);
    }
  }
  text.document()->setDocumentMargin(8);
  text.document()->clearUndoRedoStacks();
  auto format=[&](QTextCharFormat patch){
    auto c=text.textCursor();
    if(!c.hasSelection() && !text.document()->isEmpty()){
      c.select(QTextCursor::Document);c.mergeCharFormat(patch);
    }else text.mergeCurrentCharFormat(patch);
    text.setFocus();
  };
  QObject::connect(&family,&QFontComboBox::currentFontChanged,&d,[&](QFont f){
    QTextCharFormat fmt;fmt.setFontFamilies({f.family()});format(fmt);
  });
  QObject::connect(&size,&QSpinBox::valueChanged,&d,[&](int n){
    QTextCharFormat fmt;fmt.setProperty(QTextFormat::FontPixelSize,n);format(fmt);
  });
  auto toggle=[&](QString label,QString hint,QString key,auto apply){
    auto b=new QPushButton(label);b->setCheckable(true);b->setAutoDefault(false);
    b->setAccessibleName(hint);b->setToolTip(hint+" · "+key);b->setShortcut(QKeySequence(key));
    b->setFocusPolicy(Qt::NoFocus);row->addWidget(b);
    QObject::connect(b,&QPushButton::clicked,&d,[&,apply](bool on){QTextCharFormat fmt;apply(fmt,on);format(fmt);});
    return b;
  };
  auto bold=toggle("N","Negrita","Ctrl+B",[](auto &f,bool on){f.setFontWeight(on?QFont::Bold:QFont::Normal);});
  auto italic=toggle("C","Cursiva","Ctrl+I",[](auto &f,bool on){f.setFontItalic(on);});
  auto underline=toggle("S","Subrayado","Ctrl+U",[](auto &f,bool on){f.setFontUnderline(on);});
  bold->setStyleSheet("font-weight:bold");italic->setStyleSheet("font-style:italic");underline->setStyleSheet("text-decoration:underline");
  QComboBox align;align.addItems({"Izquierda","Centro","Derecha"});align.setAccessibleName("Alineación");
  row->addWidget(&align);
  QObject::connect(&align,&QComboBox::activated,&d,[&](int i){
    QTextBlockFormat fmt;fmt.setAlignment(i==1?Qt::AlignHCenter:i==2?Qt::AlignRight:Qt::AlignLeft);
    text.textCursor().mergeBlockFormat(fmt);text.setFocus();
  });
  auto sync=[&]{
    QSignalBlocker a(family),b(size);
    auto f=text.currentCharFormat().font().resolve(text.document()->defaultFont());
    family.setCurrentFont(f);size.setValue(f.pixelSize());
    bold->setChecked(f.bold());italic->setChecked(f.italic());underline->setChecked(f.underline());
    align.setCurrentIndex(text.alignment()&Qt::AlignHCenter?1:text.alignment()&Qt::AlignRight?2:0);
  };
  QObject::connect(&text,&QTextEdit::cursorPositionChanged,&d,sync);
  QObject::connect(&text,&QTextEdit::currentCharFormatChanged,&d,sync);
  sync();
  root->addWidget(&text,1);
  root->addWidget(Dialogs::label("Selecciona un fragmento para darle formato. Sin selección se aplica a todo el texto. La alineación se aplica por párrafo."));
  auto buttons=Dialogs::footer(d,root,m.text.isEmpty()?"Insertar":"Aplicar");
  auto ok=buttons->button(QDialogButtonBox::Ok);
  auto validate=[&]{ok->setEnabled(!text.toPlainText().trimmed().isEmpty());};
  QObject::connect(&text,&QTextEdit::textChanged,&d,validate);validate();
  ok->setShortcut(QKeySequence(Qt::CTRL|Qt::Key_Return));ok->setToolTip("Ctrl + Intro");
  text.setFocus();
  if(!d.exec())return false;
  auto old=m.bounds();
  bool fresh=m.text.isEmpty();
  m.text=text.toPlainText();m.rich=save(*text.document());
  if(!fresh) m.a=old.topLeft();
  if(m.boxSize.isEmpty()){
    text.document()->setDocumentMargin(0);
    text.document()->setTextWidth(-1);
    auto natural=text.document()->size();
    text.document()->setTextWidth(qBound(32.,natural.width()+2,800.));
    m.boxSize=(text.document()->size()+QSizeF(16,12)).expandedTo(QSizeF(40,30));
  }
  return true;
}
}
