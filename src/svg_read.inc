// Reader for the editable subset emitted by Canvas. No general SVG renderer.
#include <QXmlStreamReader>
namespace SvgInput {
struct Node {
  QString tag,text;
  QMap<QString,QString> attrs;
  QList<Node> children;
  QString get(QString key,QString fallback={}) const {return attrs.value(key,fallback);}
};
const QString ns="http://www.w3.org/2000/svg";
const QString doc="https://github.com/daviddoc/DOCapture";
const QString ink="http://www.inkscape.org/namespaces/inkscape";
const QString sod="http://sodipodi.sourceforge.net/DTD/sodipodi-0.dtd";

static bool read(const QByteArray &bytes,Node &root){
  QXmlStreamReader xml(bytes);
  QList<Node*> stack;
  int count=0;
  while(!xml.atEnd()){
    auto token=xml.readNext();
    if(token==QXmlStreamReader::DTD || token==QXmlStreamReader::ProcessingInstruction ||
       token==QXmlStreamReader::EntityReference)return false;
    if(xml.isStartElement()){
      if(++count>30000 || stack.size()>=7 || xml.attributes().size()>96)return false;
      auto tag=xml.name().toString();
      if(xml.namespaceUri()==sod && tag=="namedview" && stack.size()==1){
        xml.skipCurrentElement();continue;
      }
      if(xml.namespaceUri()==doc && tag=="scene")tag="docap:scene";else if(xml.namespaceUri()!=ns)return false;
      Node *n=&root;
      if(!stack.isEmpty()){
        stack.last()->children.append(Node{});
        n=&stack.last()->children.last();
      }else if(!root.tag.isEmpty())return false;
      n->tag=tag;
      for(const auto &a:xml.attributes()){
        auto uri=a.namespaceUri().toString(),k=a.name().toString(),v=a.value().toString();
        if(uri==ink){if(k=="label")n->attrs["label"]=v;continue;}
        if(uri==sod || uri=="http://www.w3.org/XML/1998/namespace")continue;
        if(uri==doc)k="docap:"+k;
        else if(!uri.isEmpty() && !(uri=="http://www.w3.org/1999/xlink" && k=="href"))return false;
        if(n->attrs.contains(k) || k.startsWith("on",Qt::CaseInsensitive))return false;
        if(k=="href" && tag!="image")return false;
        n->attrs[k]=v;
      }
      // Inline CSS takes precedence over presentation attributes.
      auto css=n->attrs.take("style");
      for(auto item:css.split(';',Qt::SkipEmptyParts)){
        auto pair=item.split(':');
        if(pair.size()!=2)return false;
        n->attrs[pair.first().trimmed()]=pair.last().trimmed();
      }
      stack<<n;
    }else if(xml.isEndElement()){
      if(stack.isEmpty())return false;
      stack.removeLast();
    }else if(xml.isCharacters() && !stack.isEmpty()){
      if((stack.last()->tag=="text" || stack.last()->tag=="tspan" || stack.last()->tag=="docap:scene"))stack.last()->text+=xml.text();
      else if(!xml.isWhitespace())return false;
    }
  }
  return !xml.hasError() && stack.isEmpty() && root.tag=="svg";
}

static bool only(const Node &n,QStringList keys){
  for(const auto &k:n.attrs.keys())if(k!="id" && k!="label" && !keys.contains(k))return false;
  return true;
}
static bool number(QString s,double &v){
  bool ok=false;
  v=s.toDouble(&ok);
  return ok && std::isfinite(v) && qAbs(v)<=1000000;
}
static bool coords(QString s,QList<double> &values){
  for(auto part:s.replace(',', ' ').simplified().split(' ')){
    double d;
    if(!number(part,d))return false;
    values<<d;
  }
  return !values.isEmpty();
}
static bool pair(QString s,QPointF &p){
  QList<double> v;
  if(!coords(s,v)||v.size()!=2)return false;
  p={v[0],v[1]};return true;
}
static bool color(QString value,QColor &c){
  if(value.size()!=7 || !value.startsWith('#'))return false;
  c=QColor(value);return c.isValid();
}
static bool parseMark(Node &g,Mark &m,QPointF &offset){
  if(g.tag!="g" || g.children.isEmpty() || g.children.size()>2)return false;
  for(auto &child:g.children){
    if(child.children.isEmpty())continue;
    if(child.tag!="text" || child.children.size()!=1 || !child.text.trimmed().isEmpty())return false;
    auto span=child.children.first();
    if(span.tag!="tspan" || !span.children.isEmpty() ||
       !only(span,{"x","y","fill","font-weight","font-size","font-family","font-style"}))return false;
    for(auto key:span.attrs.keys())if(key!="id" && key!="label")child.attrs[key]=span.get(key);
    child.text=span.text;
    child.children.clear();
  }
  auto &first=g.children.first();
  auto &last=g.children.last();
  m.type=g.get("docap:type").toInt();
  m.variant=g.get("docap:variant").toInt();
  m.width=g.get("stroke-width").toInt();
  m.group=g.get("docap:group","0").toInt();
  m.locked=g.get("docap:locked")=="1";
  m.name=g.get("label").left(64);
  if(g.get("docap:auto-label")==m.name)m.name.clear();
  double opacity;
  if(m.width<1 || m.width>36 || m.group<0 || m.group>10000000 ||
     m.variant<0 || m.variant>(m.type==Arrow?7:m.type==Bubble?4:3) ||
     !number(g.get("opacity","1"),opacity) || opacity<=0 || opacity>1)return false;
  m.opacity=qRound(opacity*100);
  if(!m.opacity || qAbs(m.opacity/100.-opacity)>1e-6)return false;
  g.attrs["opacity"]=QString::number(m.opacity/100.);
  if(!color(g.get("stroke"),m.color))return false;
  if(g.attrs.contains("docap:control")){
    if(!m.hasPoint() || !pair(g.get("docap:control"),m.control))return false;
    m.customPoint=true;
  }
  auto xy=[](const Node &n,QPointF &p){
    return pair(n.get("x")+","+n.get("y"),p);
  };
  auto rect=[&]{
    double w,h;
    if(!xy(first,m.a)||!number(first.get("width"),w)||!number(first.get("height"),h)||w<=0||h<=0)return false;
    m.b=m.a+QPointF(w,h);return true;
  };
  if(Mark::shape(m.type)){
    if(first.get("fill")!="none"){
      double alpha;
      if(!color(first.get("fill"),m.fill)||!number(first.get("fill-opacity","1"),alpha)||alpha<0||alpha>1)return false;
      m.fill.setAlpha(qRound(alpha*255));
      first.attrs["fill-opacity"]=QString::number(m.fill.alphaF(),'g',12);
    }
    m.outline=first.get("stroke")!="none";
    if(!m.outline && (!m.fill.isValid()||!m.fill.alpha()))return false;
    if(!m.outline)first.attrs["stroke"]="none";
    else if(first.attrs.contains("stroke") && !color(first.attrs.take("stroke"),m.color))return false;
  }
  switch(m.type){
    case Arrow:{
      if(g.children.size()!=2 || first.tag!="path")return false;
      auto shaft=first.get("d");
      if(shaft.startsWith('M') && shaft.count('L')==1 && !shaft.contains('C')){
        auto ends=shaft.mid(1).split('L');
        if(!pair(ends[0],m.a)||!pair(ends[1],m.b))return false;
      }else if(!pair(g.get("docap:a"),m.a)||!pair(g.get("docap:b"),m.b))return false;
      break;
    }
    case Box:case Highlight:
      if(!rect())return false;
      if(m.type==Highlight && !color(first.get("fill"),m.color))return false;
      break;
    case Oval:{
      QPointF center,radii;
      if(!pair(first.get("cx")+","+first.get("cy"),center) ||
         !pair(first.get("rx")+","+first.get("ry"),radii) || radii.x()<=0 || radii.y()<=0)return false;
      m.a=center-radii;m.b=center+radii;break;
    }
    case Step:
      if(g.children.size()!=2 || !color(first.get("fill"),m.color))return false;
      if(m.variant==1){if(!rect())return false;m.a=(m.a+m.b)/2;}
      else if(m.variant==2){
        QList<double> points;
        if(!coords(first.get("points"),points)||points.size()!=8)return false;
        m.a={points[0],points[3]};
      }else if(!pair(first.get("cx")+","+first.get("cy"),m.a))return false;
      m.b=m.a;break;
    case Bubble:case Text:
      if(last.tag!="text" || !xy(last,m.a) || last.text.contains('\n'))return false;
      m.text=last.text;m.b=m.a;
      if(m.type==Text && !color(last.get("fill"),m.color))return false;
      if(m.type==Bubble)m.fontPixels=g.get("docap:font","0").toInt();
      if(m.fontPixels<0 || m.fontPixels>180)return false;
      break;
    case Pen:{
      QList<double> points;
      if(!coords(first.get("points"),points)||points.size()<4||points.size()%2)return false;
      for(int i=0;i<points.size();i+=2)m.points<<QPointF(points[i],points[i+1]);
      m.a=m.points.first();m.b=m.points.last();break;
    }
    default:return false;
  }
  g.attrs["stroke"]=m.color.name();
  auto tr=g.get("transform").trimmed();
  if(tr.startsWith("translate(") && tr.endsWith(')')){
    QList<double> v;
    if(!coords(tr.mid(10,tr.size()-11),v)||v.size()>2)return false;
    offset={v.first(),v.value(1)};
    g.attrs.remove("transform");
  }else if(tr.startsWith("rotate(") && tr.endsWith(')')){
    QList<double> v;
    if(!coords(tr.mid(7,tr.size()-8),v)||v.size()!=3 || qAbs(v[0])>360 || v[0]!=qRound(v[0]))return false;
    m.angle=qRound(v[0]);
  }else if(!tr.isEmpty())return false;
  return true;
}

// Compare generated drawing commands, never trust metadata over visible edits.
static bool same(Node &a,Node &b){
  auto normalize=[](Node &n){
    for(auto k:n.attrs.keys())if(k=="id"||k=="label"||k.startsWith("docap:"))n.attrs.remove(k);
    if(n.tag=="text"){
      n.attrs.remove("font-family"); // DOCapture uses the local application font.
      auto &size=n.attrs["font-size"];
      if(size.endsWith("px"))size.chop(2);
    }
  };
  normalize(a);normalize(b);
  if(a.tag!=b.tag || a.text!=b.text || a.attrs!=b.attrs || a.children.size()!=b.children.size())return false;
  for(int i=0;i<a.children.size();++i)if(!same(a.children[i],b.children[i]))return false;
  return true;
}

static bool decode(Node &root,Page &page,QString &error){
  if(
     !only(root,{"width","height","viewBox","version"}))return false;
  if(!root.children.isEmpty() && root.children.first().tag=="defs" && root.children.first().children.isEmpty())
    root.children.removeFirst();
  if(root.children.isEmpty() || root.children.size()>2)return false;
  auto &base=root.children.first();
  if(base.tag!="g" || base.get("id")!="base" || !only(base,{}) || base.children.size()!=1)return false;
  auto &image=base.children.first();
  if(image.tag!="image" || !image.children.isEmpty() || !only(image,{"href","width","height"}))return false;
  const int w=root.get("width").toInt(),h=root.get("height").toInt();
  if(w<=0 || h<=0 || w>32768 || h>32768 || qint64(w)*h>64000000 ||
     image.get("width").toInt()!=w || image.get("height").toInt()!=h ||
     root.get("viewBox").simplified()!=QString("0 0 %1 %2").arg(w).arg(h))return false;
  auto href=image.attrs.take("href");
  const QString prefix="data:image/png;base64,";
  if(!href.startsWith(prefix))return false;
  auto bytes=QByteArray::fromBase64(href.mid(prefix.size()).toLatin1(),QByteArray::AbortOnBase64DecodingErrors);
  href.clear();
  QBuffer buffer(&bytes);buffer.open(QIODevice::ReadOnly);
  QImageReader reader(&buffer,"PNG");
  if(!bytes.endsWith(QByteArray::fromHex("0000000049454e44ae426082")) || reader.size()!=QSize(w,h) || !reader.read(&page.image) || page.image.size()!=QSize(w,h))return false;
  if(root.children.size()==1)return true;
  auto &layer=root.children.last();
  if(layer.tag!="g" || layer.get("id")!="annotations" || !only(layer,{"docap:first","docap:letters"}))return false;
  page.first=layer.get("docap:first","1").toInt();
  page.letters=layer.get("docap:letters")=="1";
  if(page.first<1 || page.first>999)return false;
  QList<QPointF> offsets;
  for(auto &g:layer.children){
    Mark m{};QPointF delta;
    error=QString("No se puede reconstruir el objeto %1. Conserva el SVG de Inkscape.").arg(offsets.size()+1);
    if(!parseMark(g,m,delta))return false;
    offsets<<delta;page.marks<<m;
  }
  // The verification canvas only needs the mark geometry, not a second capture.
  Page probe=page;
  probe.image=QImage(1,1,QImage::Format_RGB32);probe.image.fill(Qt::black);

  QBuffer generated;generated.open(QIODevice::WriteOnly);
  Node reference;
  if(!Canvas::restriction(probe).isEmpty() || !Canvas::writeLayers(generated,probe,false) || !read(generated.data(),reference) || reference.children.size()!=2)return false;
  auto &expected=reference.children.last().children;
  if(expected.size()!=page.marks.size())return false;
  for(int i=0;i<expected.size();++i){
    auto &source=layer.children[i];
    // Step labels are centered by Qt using local font metrics on every repaint.
    if(page.marks[i].type==Step){
      auto &label=source.children.last();
      double y;
      if(number(label.get("y"),y) &&
         qAbs(y-expected[i].children.last().get("y").toDouble())<=page.marks[i].width*.5)
        label.attrs["y"]=expected[i].children.last().get("y");
    }
    if(!same(source,expected[i])){
      error=QString("El objeto %1 contiene cambios que DOCapture no puede conservar. No se ha importado.").arg(i+1);
      return false;
    }
    page.marks[i].shift(offsets[i]);
  }
  return true;
}
}

bool Canvas::restoreSvg(const QByteArray &data,QString &error){
  Page candidate;
  error="Se necesita un SVG de DOCapture con PNG incrustado y estructura compatible.";
  if(inGesture() || !decodeSvg(data,candidate,error))return false;
  load(std::move(candidate));
  error.clear();
  return true;
}
