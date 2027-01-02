// SVG is the only project container. Simple documents use SVG objects directly.
// Complex scenes retain native properties and PNG resources in metadata and defs.
namespace SvgProject {
static QString digest(const QByteArray &v){
  return QString::fromLatin1(QCryptographicHash::hash(v,QCryptographicHash::Sha256).toHex());
}
static bool fits(QSize size){
  return size.width()>0 && size.height()>0 && size.width()<=32768 && size.height()<=32768 &&
         qint64(size.width())*size.height()<=64000000;
}
static QByteArray png(const QImage &im){
  QByteArray bytes;QBuffer b(&bytes);
  if(!fits(im.size()) || !b.open(QIODevice::WriteOnly) || !im.save(&b,"PNG"))return {};
  return bytes;
}
static QJsonArray point(QPointF p){return {p.x(),p.y()};}
static bool readPoint(QJsonValue v,QPointF &p){
  auto a=v.toArray();
  if(a.size()!=2 || !a[0].isDouble() || !a[1].isDouble())return false;
  p={a[0].toDouble(),a[1].toDouble()};
  return qAbs(p.x())<=1000000 && qAbs(p.y())<=1000000;
}
static QByteArray complexSvg(const Page &p,const QImage &view){
  if(view.isNull())return {};
  QByteArray out;
  QXmlStreamWriter x(&out);
  x.writeStartDocument();x.writeStartElement("svg");
  x.writeDefaultNamespace(SvgInput::ns);
  x.writeNamespace("http://www.w3.org/1999/xlink","xlink");
  x.writeNamespace(SvgInput::doc,"docap");
  auto dimensions=[&](const QImage &im){
    x.writeAttribute("width",QString::number(im.width()));
    x.writeAttribute("height",QString::number(im.height()));
  };
  dimensions(view);
  x.writeAttribute("viewBox",QString("0 0 %1 %2").arg(view.width()).arg(view.height()));
  QJsonArray hashes,items;
  QHash<qint64,int> resources;
  auto writeImage=[&](const QImage &im,const QString &id){
    auto data=png(im);
    if(data.isEmpty() || out.size()+4*((data.size()+2)/3)>Canvas::maxSvgBytes)return false;
    hashes.append(digest(data));
    x.writeEmptyElement("image");x.writeAttribute("id",id);dimensions(im);
    x.writeAttribute("xlink:href","data:image/png;base64,"+QString::fromLatin1(data.toBase64()));
    return true;
  };
  x.writeStartElement("defs");
  if(!writeImage(p.image,"source-0"))return {};
  resources.insert(p.image.cacheKey(),0);
  for(const auto &m:p.marks){
    QJsonArray pts;
    for(auto q:m.points)pts.append(point(q));
    QJsonObject item{{"tool",m.type},{"from",point(m.a)},{"to",point(m.b)},{"style",m.styleData()},
      {"text",m.text},{"points",pts},{"visible",m.visible},{"locked",m.locked},{"opacity",m.opacity},
      {"group",m.group},{"name",m.name},{"angle",m.angle},{"box",point({m.boxSize.width(),m.boxSize.height()})}};
    if(m.customPoint)item["control"]=point(m.control);
    if(m.type==Picture){
      auto key=m.asset.cacheKey();
      if(!resources.contains(key)){
        int index=resources.size();
        if(!writeImage(m.asset,"source-"+QString::number(index)))return {};
        resources.insert(key,index);
      }
      item["image"]=resources.value(key);
    }
    items.append(item);
  }
  x.writeEndElement();
  if(!writeImage(view,"preview"))return {};
  QJsonObject scene{{"schema",1},{"objects",items},{"images",hashes},{"margin",p.margin},
    {"start",p.start.name()},{"end",p.end.name()},{"first",p.first},{"letters",p.letters},
    {"brightness",p.brightness},{"contrast",p.contrast},{"saturation",p.saturation}};
  x.writeStartElement("metadata");
  x.writeTextElement("docap:scene",QString::fromUtf8(QJsonDocument(scene).toJson(QJsonDocument::Compact)));
  x.writeEndElement();x.writeEndElement();x.writeEndDocument();
  if(x.hasError()||out.size()>Canvas::maxSvgBytes)return {};
  return out;
}
static bool unpack(SvgInput::Node &root,Page &page){
  using namespace SvgInput;
  if(root.children.size()!=3 || !only(root,{"width","height","viewBox","version"}))return false;
  auto &defs=root.children[0],&preview=root.children[1],&meta=root.children[2];
  if(defs.tag!="defs"||defs.children.isEmpty()||meta.tag!="metadata"||meta.children.size()!=1 ||
     meta.children[0].tag!="docap:scene"||!meta.children[0].children.isEmpty())return false;
  auto scene=QJsonDocument::fromJson(meta.children[0].text.toUtf8()).object();
  auto hashes=scene["images"].toArray();
  if(scene["schema"].toInt()!=1 || hashes.size()!=defs.children.size()+1 || !scene["objects"].isArray())return false;
  QList<QImage> images;
  qint64 pixels=0;
  for(int i=0;i<hashes.size();i++){
    bool visible=i==hashes.size()-1;
    auto &node=visible?preview:defs.children[i];
    if(node.tag!="image" || !node.children.isEmpty() || !only(node,{"href","width","height"}) ||
       node.get("id")!=(visible?QString("preview"):"source-"+QString::number(i)))return false;
    auto href=node.attrs.take("href");
    const QString prefix="data:image/png;base64,";
    if(!href.startsWith(prefix))return false;
    auto bytes=QByteArray::fromBase64(href.mid(prefix.size()).toLatin1(),QByteArray::AbortOnBase64DecodingErrors);
    if(!bytes.endsWith(QByteArray::fromHex("0000000049454e44ae426082")) || digest(bytes)!=hashes[i].toString())return false;
    QBuffer b(&bytes);b.open(QIODevice::ReadOnly);
    QImageReader reader(&b,"PNG");
    QSize size(node.get("width").toInt(),node.get("height").toInt());
    if(!fits(size) || reader.size()!=size)return false;
    if(visible){
      if(root.get("width").toInt()!=size.width()||root.get("height").toInt()!=size.height()||
         root.get("viewBox").simplified()!=QString("0 0 %1 %2").arg(size.width()).arg(size.height()))return false;
    }else{
      pixels+=qint64(size.width())*size.height();
      if(pixels>96000000)return false;
      auto im=reader.read();if(im.isNull())return false;
      images<<im;
    }
  }
  page.image=images.first();
  page.first=scene["first"].toInt();page.letters=scene["letters"].toBool();
  page.margin=scene["margin"].toInt();
  page.start=QColor(scene["start"].toString());page.end=QColor(scene["end"].toString());
  page.brightness=scene["brightness"].toInt();page.contrast=scene["contrast"].toInt();
  page.saturation=scene["saturation"].toInt();
  if(page.first<1||page.first>999||page.margin<0||page.margin>300||!page.start.isValid()||!page.end.isValid()||
     root.get("width").toInt()!=page.image.width()+2*page.margin ||
     root.get("height").toInt()!=page.image.height()+2*page.margin)return false;
  for(int n:{page.brightness,page.contrast,page.saturation})if(n< -100||n>100)return false;
  for(auto val:scene["objects"].toArray()){
    auto obj=val.toObject();Mark m{};
    m.type=obj["tool"].toInt();
    if(m.type<Arrow || m.type>Picture || !readPoint(obj["from"],m.a)||!readPoint(obj["to"],m.b))return false;
    auto style=obj["style"].toObject();m.readStyle(style);
    if(!m.color.isValid() || style!=m.styleData())return false;
    if(m.type==StrokeMark && (m.variant%16>12 || (m.variant>=16 && m.variant%16>2)))return false;
    m.text=obj["text"].toString();m.visible=obj["visible"].toBool();m.locked=obj["locked"].toBool();
    m.opacity=obj["opacity"].toInt(-1);m.group=obj["group"].toInt(-1);m.angle=obj["angle"].toInt(999);
    m.name=obj["name"].toString();
    if(m.opacity<0||m.opacity>100||m.group<0||m.group>10000000||m.angle< -360||m.angle>360)return false;
    if(m.type==Cover && (!m.visible || m.opacity!=100 || m.angle || m.group))return false;
    QPointF size;
    if(!readPoint(obj["box"],size))return false;
    m.boxSize={size.x(),size.y()};
    if(obj.contains("control")){
      m.customPoint=true;
      if(!readPoint(obj["control"],m.control))return false;
    }
    if(!obj["points"].isArray())return false;
    for(auto pv:obj["points"].toArray()){
      QPointF pt;if(!readPoint(pv,pt))return false;
      m.points<<pt;
    }
    if(m.type==Picture){
      int index=obj["image"].toInt(-1);
      if(index<0||index>=images.size())return false;
      m.asset=images[index];
    }
    page.marks<<m;
  }
  return true;
}
}

QImage Canvas::snapshotImage(const Page &p){
  const auto size=p.image.size()+QSize(2*p.margin,2*p.margin);
  if(!SvgProject::fits(size))return {};
  auto base=applyAdjustments(p);
  auto result=compositeOf(p,base);
  if(result.isNull()||!p.margin)return result;
  QImage view(size,QImage::Format_ARGB32_Premultiplied);
  if(view.isNull())return {};
  view.fill(Qt::transparent);
  QPainter painter(&view);painter.translate(p.margin,p.margin);
  drawBackdrop(painter,p);painter.drawImage(0,0,result);painter.end();return view;
}
bool Canvas::decodeSvg(const QByteArray &data,Page &page,QString &error){
  SvgInput::Node root;
  if(data.size()>maxSvgBytes || !SvgInput::read(data,root))return false;
  if(!root.children.isEmpty() && root.children.first().tag=="defs" && !root.children.first().children.isEmpty()){
    error="No se puede restaurar la escena avanzada. Comprueba los recursos y la vista previa.";
    return SvgProject::unpack(root,page);
  }
  return SvgInput::decode(root,page,error);
}
QByteArray Canvas::encode(const Page &p){
  if(!SvgProject::fits(p.image.size()))return {};
  bool simple=restriction(p).isEmpty();
  for(const auto &m:p.marks)
    if(!m.visible || !m.opacity || (m.type==Pen && m.points.size()<2))simple=false;
  if(simple){
    QBuffer out;out.open(QIODevice::WriteOnly);
    if(writeLayers(out,p,false) && out.size()<=maxSvgBytes){
      Page probe;QString error;
      if(decodeSvg(out.data(),probe,error) && probe.marks.size()==p.marks.size())return out.data();
    }
  }
  auto bytes=SvgProject::complexSvg(p,snapshotImage(p));
  Page probe;QString error;
  if(bytes.isEmpty() || !decodeSvg(bytes,probe,error))return {};
  return bytes;
}
QByteArray Canvas::flattenedProject() const{
  if(inGesture() || page.image.isNull())return {};
  QBuffer output;output.open(QIODevice::WriteOnly);
  return writeSvg(output,true)?output.data():QByteArray{};
}
bool Canvas::restore(const QByteArray &bytes){
  QString error;
  return restoreSvg(bytes,error);
}
