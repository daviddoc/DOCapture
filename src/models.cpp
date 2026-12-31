#include "portable.h"
#include "models.h"
#include "dialogs.h"
#include "texttools.h"
#include <QtNetwork>
#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace Models {
const QList<Entry> &catalog() {
  static const QList<Entry> entries=[] {
    QList<Entry> out;
    QFile file(":/models.txt");
    if (!file.open(QIODevice::ReadOnly)) return out;
    while (!file.atEnd()) {
      auto fields=file.readLine().trimmed().split(' ');
      if(fields.size()<4) continue;
      out.append(Entry{QString::fromLatin1(fields[0]),QString::fromUtf8(fields.mid(3).join(' ')),
                       "best",fields[1].toLongLong(),fields[2]});
    }
    out.append(Entry{"spa","Español","fast",2294433,"6f2e04d02774a18f01bed44b1111f2cd7f3ba7ac9dc4373cd3f898a40ea6b464"});
    out.append(Entry{"eng","Inglés","fast",4113088,"7d4322bd2a7749724879683fc3912cb542f19906c83bcc1a52132556427170b2"});
    return out;
  }();
  return entries;
}
QUrl Entry::url() const {
  const QString repo=kind=="best"?"tessdata_best/e12c65a915945e4c28e237a9b52bc4a8f39a0cec":"tessdata_fast/4.1.0";
  return QUrl("https://raw.githubusercontent.com/tesseract-ocr/"+repo+"/"+code+".traineddata");
}
QString Entry::path(const QSettings &cfg) const {
  return QFileInfo(cfg.fileName()).absolutePath()+"/ocr/"+kind+"/"+code+".traineddata";
}
bool Entry::installed(const QSettings &cfg) const {
  QFileInfo f(path(cfg));
  return f.isFile() && f.isReadable() && f.size()==size;
}
QString active(const QSettings &cfg,const QString &code){
  auto kind=cfg.value("ocr/models/"+code).toString();
  if(!kind.isEmpty())
    for(const auto &m:catalog())
      if(m.code==code && m.kind==kind && m.installed(cfg)) return m.path(cfg);
  return {};
}
QString label(QString code){
  QStringList parts=code.split('+');
  for(auto &part:parts)
    for(const auto &m:catalog())if(m.code==part){part=m.name;break;}
  return parts.join(" + ");
}
QStringList options(const QSettings &cfg,const QByteArray &list){
  QString all=QString::fromUtf8(list);
  for(const auto &m:catalog())
    if(m.installed(cfg) && cfg.value("ocr/models/"+m.code).toString()==m.kind) all+="\n"+m.code;
  auto result=TextTools::languages(all);
  const auto saved=cfg.value("text/lang").toString();
  const auto parts=saved.split('+');
  if(parts.size()>1 && parts.size()<=4 && !result.contains(saved)
      && std::all_of(parts.begin(),parts.end(),[&](const QString &id){return result.contains(id);}))
    result.append(saved);
  return result;
}
QString dataPath(const QSettings &cfg,const QString &exe){
  QString base=Portable::get(cfg,"text/tessdata").toString();
  if(base.isEmpty() && (!Portable::root().isEmpty() || QFileInfo(exe).absolutePath()==QCoreApplication::applicationDirPath())){
    for(const auto &local:{QCoreApplication::applicationDirPath()+"/tessdata",
                          Portable::home()+"/runtime/tessdata",Portable::home()+"/tessdata"}){
      if(QFileInfo(local).isDir()){base=local;break;}
    }
  }
  if(base.isEmpty())base=qEnvironmentVariable("TESSDATA_PREFIX");
  return base.isEmpty()?QString():QDir(base).absolutePath();
}
// Only expose the selected languages to the child process. Do not write to system tessdata.
QString stage(const QSettings &cfg,const QStringList &codes,const QString &base,
              const QString &dest,bool needOsd,bool needFont){
  if(dest.isEmpty())return "No se pudo crear una carpeta temporal.";
  auto link=[&](QString src,QString name)->QString{
    if(src.isEmpty()||!QFileInfo(src).isReadable())return "Falta "+name+". Revisa los motores e idiomas.";
    auto file=dest+"/"+name;
    if(!QDir().mkpath(QFileInfo(file).absolutePath()))return "No se pudo crear la carpeta de idiomas.";
    const auto source=QFileInfo(src).canonicalFilePath();
#ifdef Q_OS_WIN
    bool linked=CreateHardLinkW(QDir::toNativeSeparators(file).toStdWString().c_str(),
                                 QDir::toNativeSeparators(source).toStdWString().c_str(),nullptr);
#else
    bool linked=::link(QFile::encodeName(source).constData(),QFile::encodeName(file).constData())==0;
#endif
    if(!linked && !QFile::copy(source,file))return "No se pudo preparar "+name+". Comprueba el espacio disponible.";
    return {};
  };
  static const QRegularExpression safe("^[a-zA-Z0-9_]+(/[a-zA-Z0-9_]+)?$");
  for(const auto &code:codes){
    if(!safe.match(code).hasMatch())return "Código de idioma incorrecto.";
    const QString name=code+".traineddata";
    auto file=active(cfg,code);
    if(file.isEmpty()&&!base.isEmpty())file=base+"/"+name;
    auto error=link(file,name);
    if(!error.isEmpty())return error;
  }
  for(const auto &name:QStringList{"osd.traineddata","pdf.ttf"}){
    if(name=="pdf.ttf"?!needFont:!needOsd)continue;
    auto error=link(base.isEmpty()?QString():base+"/"+name,name);
    if(!error.isEmpty())return error;
  }
  return {};
}

class Transfer {
  const Entry &entry;
  QSaveFile target;
  QCryptographicHash hash{QCryptographicHash::Sha256};
public:
  qint64 count=0;
  QString error;
  Transfer(const Entry &m,const QSettings &cfg):entry(m),target(m.path(cfg)){
    if(!QDir().mkpath(QFileInfo(target.fileName()).absolutePath())||!target.open(QIODevice::WriteOnly))
      error="No se puede escribir en la carpeta de modelos.";
  }
  void append(QIODevice &source){
    char buffer[65536];
    while(error.isEmpty()&&source.bytesAvailable()>0){
      qint64 n=source.read(buffer,sizeof buffer);
      if(n<=0){error="No se pudo leer el modelo.";break;}
      if(count+n>entry.size){error="El archivo supera el tamaño del modelo seleccionado.";break;}
      if(target.write(buffer,n)!=n){error="No se pudo guardar el modelo. Comprueba el espacio disponible.";break;}
      hash.addData(QByteArrayView(buffer,n));count+=n;
    }
  }
  QString finish(){
    if(!error.isEmpty())return error;
    if(count!=entry.size||hash.result().toHex()!=entry.sha)
      return "El tamaño o la huella SHA-256 no coinciden con la versión oficial del catálogo.";
    if(!target.commit())return "No se pudo completar la instalación.";
    return {};
  }
};
QString install(const Entry &entry,const QSettings &cfg,QIODevice &source){
  Transfer transfer(entry,cfg);
  transfer.append(source);
  return transfer.finish();
}
QString download(const Entry &m,const QSettings &cfg,QWidget *parent){
  Transfer transfer(m,cfg);
  if(!transfer.error.isEmpty())return transfer.error;
  QNetworkAccessManager net;
  QNetworkRequest req(m.url());
  req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
  req.setTransferTimeout(25000);
  req.setRawHeader("Accept-Encoding","identity");
  QProgressDialog progress("Descargando "+m.name+"…","Cancelar",0,int(m.size),parent);
  progress.setWindowModality(Qt::ApplicationModal);
  progress.setAutoClose(false);progress.setAutoReset(false);progress.setMinimumDuration(0);
  QEventLoop loop;
  auto reply=net.get(req);
  reply->setReadBufferSize(256*1024);
  QObject::connect(&progress,&QProgressDialog::canceled,reply,&QNetworkReply::abort);
  QObject::connect(reply,&QNetworkReply::finished,&loop,&QEventLoop::quit);
  QObject::connect(reply,&QIODevice::readyRead,&loop,[&]{
    transfer.append(*reply);
    if(!transfer.error.isEmpty())reply->abort();
  });
  QTimer tick;
  QObject::connect(&tick,&QTimer::timeout,&loop,[&]{progress.setValue(int(transfer.count));});
  tick.start(120);
  if(!reply->isFinished())loop.exec();
  tick.stop();progress.hide();
  if(progress.wasCanceled())return "Cancelado";
  if(!transfer.error.isEmpty())return transfer.error;
  if(reply->error()!=QNetworkReply::NoError)return reply->errorString();
  if(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()!=200)return "Respuesta HTTP inesperada.";
  transfer.append(*reply);
  return transfer.finish();
}
} // namespace Models

namespace TextTools {
static QString mb(qint64 bytes){
  return QLocale().toString(bytes/1000000.0,'f',1)+" MB";
}
static QString folded(QString s){
  return s.toCaseFolded().normalized(QString::NormalizationForm_D)
      .remove(QRegularExpression("\\p{Mn}"));
}
void manageModels(QWidget *parent,QSettings &cfg,const QByteArray &list){
  const auto native=languages(QString::fromUtf8(list));
  QDialog d(parent);
  auto root=Dialogs::root(d,"Modelos e idiomas",745,600);
  auto summary=Dialogs::label("");
  root->addWidget(summary);
  auto query=new QLineEdit;
  query->setPlaceholderText("Buscar idioma o código…");
  query->setAccessibleName("Buscar idioma o código");
  query->setClearButtonEnabled(true);
  auto filter=new QCheckBox("Solo instalados");
  auto search=new QHBoxLayout;
  search->addWidget(query,1);search->addWidget(filter);root->addLayout(search);
  auto table=new QTreeWidget;
  table->setRootIsDecorated(false);table->setStyleSheet("QTreeView::item { padding: 3px 6px; } QHeaderView::section { padding: 4px 6px; }");
  table->setHeaderLabels({"Idioma","Modelo","Tamaño","Estado"});
  table->setAccessibleName("Modelos de reconocimiento");
  table->header()->setStretchLastSection(false);
  table->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
  table->header()->setSectionResizeMode(0,QHeaderView::Stretch);
  table->setSelectionMode(QAbstractItemView::SingleSelection);
  root->addWidget(table,1);
  auto details=Dialogs::label("");
  root->addWidget(details);
  auto actions=new QHBoxLayout;
  auto get=new QPushButton("Descargar");
  auto manual=new QPushButton("Importar…");
  auto browser=new QPushButton("Web oficial");
  auto remove=new QPushButton("Eliminar…");
  auto use=new QPushButton("Usar idioma");
  auto close=new QPushButton("Cerrar");
  for(auto b:{get,manual,browser,remove,use,close})b->setAutoDefault(false);
  for(auto b:{get,manual,browser,remove})actions->addWidget(b);
  root->addLayout(actions);
  root->addWidget(Dialogs::label("Best prioriza precisión. Rápido prioriza velocidad. Solo se descarga el archivo elegido. Las imágenes se procesan en este equipo."));
  auto end=new QHBoxLayout;
  auto folder=new QPushButton("Abrir carpeta");
  folder->setAutoDefault(false);
  end->addWidget(folder);end->addStretch();end->addWidget(close);end->addWidget(use);
  root->addLayout(end);
  use->setObjectName("primary");
  auto entries=Models::catalog();
  for(auto code:native)if(!code.contains('+'))entries.append({code,Models::label(code),"local",0,{}});
  std::stable_sort(entries.begin(),entries.end(),[](auto &a,auto &b){
    return QString::localeAwareCompare(a.name,b.name)<0;
  });
  const auto dir=QFileInfo(cfg.fileName()).absolutePath()+"/ocr";
  auto local=[](const Models::Entry &m){return m.kind=="local";};
  auto ready=[&](const Models::Entry &m){return local(m)||m.installed(cfg);};
  auto inUse=[&](const Models::Entry &m){
    auto path=Models::active(cfg,m.code);
    return local(m)?path.isEmpty():path==m.path(cfg);
  };
  auto selected=[&]{return table->currentItem()?table->currentItem()->data(0,Qt::UserRole).toInt():-1;};
  auto controls=[&]{
    int i=selected();
    bool valid=i>=0;
    for(auto button:{get,manual,browser})button->setEnabled(valid&&!local(entries[i]));
    remove->setEnabled(valid&&!local(entries[i])&&QFile::exists(entries[i].path(cfg)));
    use->setEnabled(valid&&ready(entries[i]));
    get->setText(valid&&!local(entries[i])&&ready(entries[i])?"Reinstalar":"Descargar");
    if(!valid){details->setText("No hay coincidencias. Prueba otro término o desactiva el filtro.");return;}
    const auto &m=entries[i];
    details->setText(local(m)?"Disponible en Tesseract. DOCapture conserva este archivo en su ubicación original.":
     m.code+".traineddata · "+mb(m.size)+" · Tesseract "+(m.kind=="best"?"Best":"Fast"));
    details->setToolTip(QString::fromLatin1(m.sha));
  };
  auto rebuild=[&]{
    int keep=selected();
    QSignalBlocker guard(table);
    table->clear();
    QString wanted=cfg.value("text/lang","spa").toString().section('+',0,0);
    qint64 used=0;int installed=0;QTreeWidgetItem *focus=nullptr;
    auto needle=folded(query->text().trimmed());
    for(int i=0;i<entries.size();i++){
      const auto &m=entries[i];bool present=ready(m);
      if(!local(m)){
        used+=QFileInfo(m.path(cfg)).size();
        if(present)installed++;
      }
      if(filter->isChecked()&&!present)continue;
      auto type=local(m)?QString("Local"):m.kind=="best"?QString("Best"):QString("Rápido");
      if(!folded(m.name+" "+m.code+" "+type).contains(needle))continue;
      bool enabled=present&&inUse(m);
      auto item=new QTreeWidgetItem(table,{m.name+" · "+m.code,type,local(m)?QString("—"):mb(m.size),
        enabled?QString("Activo"):present?QString("Instalado"):QString("Disponible")});
      item->setData(0,Qt::UserRole,i);
      if(enabled){auto font=item->font(3);font.setBold(true);item->setFont(3,font);}
      if(i==keep||(!focus&&m.code==wanted))focus=item;
    }
    summary->setText(QString("123 idiomas y variantes Best · %1 descargas instaladas · %2 en disco").arg(installed).arg(mb(used)));
    if(!focus)focus=table->topLevelItem(0);
    if(focus){table->setCurrentItem(focus);table->scrollToItem(focus);}
    controls();
  };
  auto activate=[&](const Models::Entry &m){
    if(!ready(m))return;
    if(local(m))cfg.remove("ocr/models/"+m.code);
    else cfg.setValue("ocr/models/"+m.code,m.kind);
    cfg.setValue("text/lang",m.code);
    cfg.sync();
    if(cfg.status()!=QSettings::NoError)QMessageBox::warning(&d,"Preferencias","No se pudo guardar la selección para el próximo inicio.");
  };
  QObject::connect(query,&QLineEdit::textChanged,&d,rebuild);
  QObject::connect(filter,&QCheckBox::toggled,&d,rebuild);
  QObject::connect(table,&QTreeWidget::currentItemChanged,&d,controls);
  QObject::connect(close,&QPushButton::clicked,&d,&QDialog::accept);
  QObject::connect(folder,&QPushButton::clicked,&d,[&]{
    if(!QDir().mkpath(dir)||!QDesktopServices::openUrl(QUrl::fromLocalFile(dir)))
      QMessageBox::information(&d,"Carpeta de modelos",dir);
  });
  QObject::connect(use,&QPushButton::clicked,&d,[&]{
    if(selected()<0)return;
    activate(entries[selected()]);d.accept();
  });
  auto web=[&](const Models::Entry &m){
    if(!QDesktopServices::openUrl(m.url()))QMessageBox::information(&d,"Descarga oficial",m.url().toString());
  };
  QObject::connect(browser,&QPushButton::clicked,&d,[&]{if(selected()>=0)web(entries[selected()]);});
  auto transfer=[&](bool online){
    if(selected()<0)return;
    auto m=entries[selected()];
    if(local(m))return;
    QString error;
    if(online)error=Models::download(m,cfg,&d);
    else{
      QString path=QFileDialog::getOpenFileName(&d,"Importar "+m.code+".traineddata",{},"Tesseract (*.traineddata);;Todos (*)");
      if(path.isEmpty())return;
      QFile f(path);
      error=f.open(QIODevice::ReadOnly)?Models::install(m,cfg,f):f.errorString();
    }
    if(error=="Cancelado")return;
    if(!error.isEmpty()){
      if(online&&QMessageBox::question(&d,"Descarga incompleta",error+"\n\n¿Abrir la descarga oficial en tu navegador? Después elige Importar para cargar "+m.code+".traineddata.")==QMessageBox::Yes)web(m);
      else if(!online)QMessageBox::warning(&d,"No se pudo importar",error);
      return;
    }
    activate(m);rebuild();details->setText(m.name+" instalado y seleccionado. Cierra el gestor para continuar.");
  };
  QObject::connect(get,&QPushButton::clicked,&d,[&]{transfer(true);});
  QObject::connect(manual,&QPushButton::clicked,&d,[&]{transfer(false);});
  QObject::connect(remove,&QPushButton::clicked,&d,[&]{
    if(selected()<0)return;
    auto m=entries[selected()];
    if(local(m)||QMessageBox::question(&d,"Eliminar modelo","¿Eliminar "+m.name+" ("+m.kind+") de DOCapture?")!=QMessageBox::Yes)return;
    if(!QFile::remove(m.path(cfg))){QMessageBox::warning(&d,"Modelos","No se pudo eliminar el archivo.");return;}
    if(cfg.value("ocr/models/"+m.code).toString()==m.kind)cfg.remove("ocr/models/"+m.code);
    rebuild();
  });
  rebuild();query->setFocus();d.exec();
}
}
