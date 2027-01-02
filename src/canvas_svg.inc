// Included after arrowPath, lettering and fontFor to share the canvas geometry.
#include <QXmlStreamWriter>

QString Canvas::svgRestriction() const {return restriction(page);}
QString Canvas::restriction(const Page &page){
  for(const auto &m:page.marks)
    if(m.type==Cover || m.type==Blur || m.type==Mosaic)
      return "Hay zonas protegidas. La copia debe excluir la captura original.";
  if(page.margin || page.brightness || page.contrast || page.saturation)
    return "Esta versión conserva el marco y los ajustes de imagen solo al aplanar.";
  for(const auto &m:page.marks){
    if(!m.visible || !m.opacity)continue;
    if(m.shadow.enabled || !m.rich.isEmpty() || (m.type==Box && (m.variant&2)))
      return "Las sombras y el texto enriquecido requieren aplanar esta copia.";
    switch(m.type){
      case Arrow:case Box:case Oval:case Step:case Pen:case Highlight:break;
      case Text:case Bubble:
        if(!m.boxSize.isEmpty() || m.text.contains('\n') || m.text.contains('\r'))
          return "El texto con ajuste de líneas requiere aplanar esta copia.";
        break;
      default:return "Esta captura incluye herramientas aún sin representación SVG editable.";
    }
  }
  return {};
}

bool Canvas::writeSvg(QIODevice &out,bool flatten) const {
  if(!out.isWritable() || inGesture() || page.image.isNull() ||
     (!flatten && !svgRestriction().isEmpty()))return false;
  if(!flatten)return writeLayers(out,page,false);
  Page copy;copy.image=renderImage();
  return writeLayers(out,copy,true);
}
bool Canvas::writeLayers(QIODevice &out,const Page &page,bool flatten){
  const auto &source=page.image;
  if(source.isNull())return false;
  // Borrow the immutable pixels without copying input text or color metadata.
  // Indexed formats require the original palette, so convert those explicitly.
  QImage pixels,converted;
  if(source.format()==QImage::Format_RGB32 || source.format()==QImage::Format_ARGB32 ||
     source.format()==QImage::Format_ARGB32_Premultiplied){
    pixels=QImage(source.constBits(),source.width(),source.height(),source.bytesPerLine(),source.format());
  }else{
    converted=source.convertToFormat(QImage::Format_ARGB32);
    if(converted.isNull())return false;
    pixels=QImage(converted.constBits(),converted.width(),converted.height(),converted.bytesPerLine(),
                  converted.format());
  }
  if(pixels.isNull())return false;
  QByteArray png;
  QBuffer buffer(&png);
  if(!buffer.open(QIODevice::WriteOnly) || !pixels.save(&buffer,"PNG"))return false;
  const auto size=pixels.size();
  pixels={};
  QXmlStreamWriter x(&out);
  auto start=[&](QString tag){x.writeStartElement(tag);};
  auto end=[&]{x.writeEndElement();};
  auto attr=[&](QString k,QString v){x.writeAttribute(k,v);};
  auto num=[](double n){return QString::number(n,'g',12);};
  auto val=[&](QString k,double n){attr(k,num(n));};
  auto pt=[&](QPointF p){return num(p.x())+","+num(p.y());};
  auto layer=[&](QString id,QString title){
    start("g");attr("id",id);attr("inkscape:groupmode","layer");attr("inkscape:label",title);
  };
  x.writeStartDocument();
  start("svg");
  x.writeDefaultNamespace("http://www.w3.org/2000/svg");
  x.writeNamespace("http://www.w3.org/1999/xlink","xlink");
  x.writeNamespace("http://www.inkscape.org/namespaces/inkscape","inkscape");
  x.writeNamespace("https://github.com/daviddoc/DOCapture","docap");
  val("width",size.width());val("height",size.height());
  attr("viewBox",QString("0 0 %1 %2").arg(size.width()).arg(size.height()));
  layer("base",flatten?"Imagen visible":"Captura");
  start("image");val("width",size.width());val("height",size.height());
  attr("xlink:href","data:image/png;base64,"+QString::fromLatin1(png.toBase64()));
  end();end();png.clear();
  if(!flatten){
    layer("annotations","Anotaciones");
    val("docap:first",page.first);val("docap:letters",page.letters);
    int step=0,index=0;
    for(const auto &m:page.marks){
      if(!m.visible || !m.opacity)continue;
      auto r=m.bounds();
      auto c=r.center();
      auto color=m.color.name();
      auto shape=[&](QString fill){
        attr("fill",fill);
        if(m.fill.isValid())val("fill-opacity",m.fill.alphaF());
        if(!m.outline)attr("stroke","none");
      };
      auto rect=[&](double radius){
        start("rect");val("x",r.x());val("y",r.y());val("width",r.width());val("height",r.height());
        if(radius)val("rx",radius);
      };
      auto oval=[&]{
        start("ellipse");val("cx",c.x());val("cy",c.y());val("rx",r.width()/2);val("ry",r.height()/2);
      };
      auto path=[&](const QPainterPath &p){
        QString d;
        for(int i=0;i<p.elementCount();++i){
          const auto e=p.elementAt(i);
          d+=e.isMoveTo()?"M":e.isLineTo()?"L":e.isCurveTo()?"C":" ";
          d+=pt(e);
        }
        start("path");attr("d",d);
      };
      auto text=[&](QString s,QPointF pos,QFont f,QString ink,bool center){
        start("text");val("x",pos.x());val("y",pos.y());
        attr("xml:space","preserve");attr("font-family",QFontInfo(f).family());val("font-size",f.pixelSize());
        if(f.bold())attr("font-weight","bold");
        if(f.italic())attr("font-style","italic");
        if(center)attr("text-anchor","middle");
        attr("fill",ink);attr("stroke","none");x.writeCharacters(s);end();
      };
      const QStringList names={"","","Flecha","Rectángulo","Elipse","Paso","Texto","Trazo","","Resaltado","Bocadillo"};
      start("g");attr("id","mark-"+QString::number(++index));
      attr("inkscape:label",m.name.isEmpty()?names.value(m.type)+" "+QString::number(index):m.name);
      if(m.name.isEmpty())attr("docap:auto-label",names.value(m.type)+" "+QString::number(index));
      val("docap:type",m.type);val("docap:variant",m.variant);
      if(m.group)val("docap:group",m.group);
      if(m.locked)val("docap:locked",1);
      if(m.type==Arrow){attr("docap:a",pt(m.a));attr("docap:b",pt(m.b));}
      if(m.customPoint)attr("docap:control",pt(m.control));
      if(m.type==Bubble)val("docap:font",m.fontPixels);
      if(m.angle)attr("transform",QString("rotate(%1 %2 %3)").arg(m.angle).arg(num(c.x()),num(c.y())));
      val("opacity",m.opacity/100.);attr("fill","none");attr("stroke",color);
      val("stroke-width",m.width);attr("stroke-linecap","round");attr("stroke-linejoin","round");
      switch(m.type){
        case Arrow:{
          auto a=arrowPath(m);path(a.shaft);
          if(m.variant==2)attr("stroke-dasharray",num(4*m.width)+" "+num(2*m.width));
          end();path(a.heads);if(m.variant==6)attr("fill",color);end();break;
        }
        case Box:case Oval:
          if(m.type==Box)rect(m.variant&1?2*m.width:0);else oval();
          shape(m.fill.isValid()?m.fill.name():"none");end();break;
        case Pen:{
          QString points;for(auto p:m.points)points+=pt(p)+" ";
          start("polyline");attr("points",points);end();break;
        }
        case Highlight:rect(0);attr("stroke","none");attr("fill",color);val("fill-opacity",100./255);end();break;
        case Step:{
          auto label=page.label(step++);val("docap:sequence",step);
          if(m.variant==1)rect(m.width);
          else if(m.variant==2){
            start("polygon");attr("points",pt({c.x(),r.top()})+" "+pt({r.right(),c.y()})+" "+pt({c.x(),r.bottom()})+" "+pt({r.left(),c.y()}));
          }else oval();
          attr("fill",color);attr("stroke","none");end();
          auto f=fontFor(m.width);
          auto len=QFontMetricsF(f).horizontalAdvance(label);
          if(len>r.width()*.73)f.setPixelSize(qMax(1,int(f.pixelSize()*.73*r.width()/len)));
          QFontMetricsF fm(f);
          text(label,c+QPointF(0,(fm.ascent()-fm.descent())/2),f,m.color.lightness()>130?"#000000":"#ffffff",true);
          break;
        }
        case Bubble:
          path(bubblePath(m));shape(m.fill.isValid()?m.fill.name():"none");end();
          if(m.fill.isValid() && m.fill.alpha()>100)color=m.fill.lightness()>130?"#111827":"#ffffff";
          [[fallthrough]];
        case Text:text(m.text,m.a,lettering(m),color,false);break;
        default:return false;
      }
      end();
    }
    end();
  }
  end();x.writeEndDocument();
  return !x.hasError();
}
