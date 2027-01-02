#include "updates.h"
#include "portable.h"
#include <QtNetwork>
#include <memory>
namespace Updates {
static const QString current=QStringLiteral(DOCAPTURE_VERSION);
static const QString github="https://github.com/daviddoc/DOCapture/releases";
static QString prefs(){return Portable::config()+"/updates.ini";}
static QString checkedKey(){return "checked/"+Portable::platform+"/"+current;}
bool due(qint64 last,qint64 now){
  return last<=0 || now<last || now-last>=6*60*60;
}
QString assetName(QString version){
#ifdef Q_OS_WIN
  return "DOCapture-"+version+"-Windows-Portable-x64.zip";
#else
  return "DOCapture-"+version+"-linux-x86_64";
#endif
}
Release parse(QByteArray data,QString &error){
  error.clear();
  auto obj=QJsonDocument::fromJson(data).object();
  QString tag=obj["tag_name"].toString();
  static const QRegularExpression valid(R"(^v[0-9]{1,6}\.[0-9]{1,6}\.[0-9]{1,6}$)");
  if(!valid.match(tag).hasMatch() || obj["draft"].toBool(true) || obj["prerelease"].toBool(true)){
    error="No se ha encontrado una versión estable compatible.";return {};
  }
  QString version=tag.mid(1);
  if(QVersionNumber::fromString(version)<=QVersionNumber::fromString(current))return {};
  auto name=assetName(version);
  for(auto value:obj["assets"].toArray()){
    auto a=value.toObject();
    if(a["name"].toString()!=name)continue;
    auto url=github+"/download/"+tag+"/"+name;
    auto hash=a["digest"].toString();
    auto size=a["size"].toInteger();
    if(a["browser_download_url"].toString()!=url || size<=0 || size>512LL*1024*1024 ||
       hash.size()!=71 || !QRegularExpression("^sha256:[0-9a-f]{64}$").match(hash).hasMatch())break;
    return {version,obj["body"].toString().left(16000),url,hash.mid(7).toLatin1(),size};
  }
  error="Falta el paquete oficial o su suma SHA-256. No se instalará.";return {};
}
static QNetworkReply *request(QObject *owner,QString url){
  auto net=new QNetworkAccessManager(owner);
  QNetworkRequest req{QUrl(url)};
  req.setRawHeader("User-Agent","DOCapture/" DOCAPTURE_VERSION);
  req.setTransferTimeout(30000);
  req.setMaximumRedirectsAllowed(5);
  req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::NoLessSafeRedirectPolicy);
  auto reply=net->get(req);
  reply->setReadBufferSize(512*1024);
  QObject::connect(reply,&QNetworkReply::finished,net,&QObject::deleteLater);
  return reply;
}
Manager::Manager(QSystemTrayIcon *icon):tray(icon){
  periodic.setInterval(6*60*60*1000);
  connect(&periodic,&QTimer::timeout,this,[this]{check(false);});
  periodic.start();
  QTimer::singleShot(12000,this,[this]{check(false);});
}
void renderIndicator(QPushButton *button,State state,QString version,int percent){
  const auto installed="DOCapture "+current;
  QString text=installed;
  switch(state){
    case State::Idle: text+=" · Actualizaciones";break;
    case State::Checking: text="Buscando actualizaciones…";break;
    case State::Current: text+=" · Al día";break;
    case State::Available: text="Actualizar a "+version;break;
    case State::Downloading: text=QString("Descargando… %1 %").arg(percent);break;
    case State::Failed: text="Actualizaciones · Sin verificar";break;
  }
  const bool highlight=state==State::Available;
  if(!button->property("available").isValid() || button->property("available").toBool()!=highlight){
    button->setProperty("available",highlight);
    button->setStyleSheet(highlight ?
      "QPushButton {background:#60a5fa;color:#081c35;border:1px solid #74b2fd;border-radius:6px;min-height:26px;padding:5px 12px;} QPushButton:hover,QPushButton:focus {background:#91caff;border-color:#1d4ed8;}" :
      "QPushButton {background:transparent;border:1px solid transparent;border-radius:6px;min-height:26px;padding:5px 12px;} QPushButton:hover,QPushButton:focus {border-color:#60a5fa;background:rgba(96,165,250,35);}");
  }
  button->setText(text);
  button->setAccessibleName("Abrir actualizaciones · "+text);
}
void Manager::refreshIndicator(){
  if(indicator)renderIndicator(indicator,state,release.version,progress);
}
void Manager::attach(QPushButton *button){
  indicator=button;
  if(!button)return;
  connect(button,&QPushButton::clicked,this,&Manager::open,Qt::UniqueConnection);
  refreshIndicator();
}
void Manager::showState(QString s){
  refreshIndicator();
  message=s;
  if(!dialog)return;
  status->setText(s);
  notes->setPlainText(release.notes);
  notes->setVisible(!release.notes.isEmpty());
  checkButton->setEnabled(!working);
  installButton->setVisible(!release.version.isEmpty());
  installButton->setEnabled(!working && !Portable::root().isEmpty());
}
void Manager::open(){
  if(dialog){dialog->showNormal();dialog->raise();dialog->activateWindow();return;}
  auto d=new QDialog;
  dialog=d;
  d->setAttribute(Qt::WA_DeleteOnClose);
  d->setWindowTitle("Acerca de y actualizaciones");
  d->resize(QSize(540,370).boundedTo(d->screen()->availableGeometry().size()));
  auto col=new QVBoxLayout(d);
  auto title=new QLabel("DOCapture "+current+" · "+Portable::platform);
  title->setObjectName("heading");col->addWidget(title);
  status=new QLabel;status->setTextFormat(Qt::PlainText);status->setWordWrap(true);col->addWidget(status);
  notes=new QPlainTextEdit;notes->setReadOnly(true);notes->setAccessibleName("Novedades");col->addWidget(notes,1);
  auto automatic=new QCheckBox("Consultar GitHub cada seis horas, también al iniciar si corresponde");
  automatic->setChecked(QSettings(prefs(),QSettings::IniFormat).value("auto",true).toBool());
  connect(automatic,&QCheckBox::toggled,d,[](bool on){QSettings(prefs(),QSettings::IniFormat).setValue("auto",on);});
  col->addWidget(automatic);
  auto online=new QPushButton("Ver versiones en GitHub");
  connect(online,&QPushButton::clicked,d,[]{QDesktopServices::openUrl(QUrl(github));});
  col->addWidget(online);
  checkButton=new QPushButton("Buscar actualizaciones");
  installButton=new QPushButton("Descargar e instalar…");
  installButton->setObjectName("primary");
  col->addWidget(checkButton);col->addWidget(installButton);
  connect(checkButton,&QPushButton::clicked,this,[this]{check(true);});
  connect(installButton,&QPushButton::clicked,this,[this]{download();});
  showState(message.isEmpty()?"La instalación siempre requiere tu confirmación.":message);
  d->show();
}
void Manager::check(bool manual){
  if(working)return;
  if(!manual){
    QSettings settings(prefs(),QSettings::IniFormat);
    if(!settings.value("auto",true).toBool())return;
    const auto now=QDateTime::currentSecsSinceEpoch();
    const auto last=settings.value(checkedKey()).toLongLong();
    if(!due(last,now)){
      state=State::Current;refreshIndicator();
      periodic.start(int((21600-(now-last))*1000));
      return;
    }
  }
  periodic.start(21600000);
  working=true;state=State::Checking;release={};showState("Consultando GitHub…");
  auto r=request(this,"https://api.github.com/repos/daviddoc/DOCapture/releases/latest");
  auto buffer=std::make_shared<QByteArray>();
  connect(r,&QIODevice::readyRead,this,[r,buffer]{
    buffer->append(r->readAll());
    if(buffer->size()>2*1024*1024)r->abort();
  });
  connect(r,&QNetworkReply::finished,this,[this,r,buffer]{
    working=false;
    state=State::Failed;
    if(r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()==404){
      showState("No hay una publicación estable disponible en GitHub.");return;
    }
    if(r->error()!=QNetworkReply::NoError){showState("No se pudo consultar GitHub. "+r->errorString());return;}
    QString error;
    release=parse(*buffer,error);
    if(error.isEmpty()){
      state=release.version.isEmpty()?State::Current:State::Available;
      // A pending update must still be offered after restarting.
      QSettings settings(prefs(),QSettings::IniFormat);
      if(release.version.isEmpty())settings.setValue(checkedKey(),QDateTime::currentSecsSinceEpoch());
      else settings.remove(checkedKey());
    }
    if(release.version.isEmpty()){showState(error.isEmpty()?"No hay una versión más reciente.":error);return;}
    auto msg="Disponible "+release.version+" · "+QLocale().formattedDataSize(release.size);
    if(Portable::root().isEmpty())msg+=" · Instalación manual desde GitHub.";
    showState(msg);
    if(!dialog && tray)tray->showMessage("DOCapture",msg+" Abre Acerca de y actualizaciones.");
  });
}
void Manager::download(){
  if(working || release.version.isEmpty() || Portable::root().isEmpty())return;
  if(blocked()){showState("Guarda el proyecto y termina la captura o Studio antes de actualizar.");return;}
  working=true;
  const auto answer=QMessageBox::question(dialog,"Actualizar DOCapture",
      "¿Descargar la versión "+release.version+" para "+Portable::platform+" y reiniciar? Se conservarán tus datos y una copia de la versión anterior.",
      QMessageBox::Yes|QMessageBox::No,QMessageBox::No);
  working=false;
  if(answer!=QMessageBox::Yes || !dialog || blocked())return;
  auto temp=std::make_shared<QTemporaryDir>(Portable::root()+"/.docapture-update-XXXXXX");
  if(!temp->isValid()){showState("La carpeta no admite escritura.");return;}
#ifdef Q_OS_WIN
  auto file=std::make_shared<QFile>(temp->filePath("package.zip"));
#else
  auto file=std::make_shared<QFile>(temp->filePath("package"));
#endif
  if(!file->open(QIODevice::WriteOnly|QIODevice::NewOnly)){showState("No se pudo preparar la descarga.");return;}
  working=true;state=State::Downloading;progress=0;showState("Descargando…");
  auto r=request(this,release.url);
  if(dialog)connect(dialog,&QDialog::finished,r,[r]{if(r->isRunning())r->abort();});
  auto hash=std::make_shared<QCryptographicHash>(QCryptographicHash::Sha256);
  connect(r,&QIODevice::readyRead,this,[this,r,file,hash]{
    auto bytes=r->readAll();
    if(file->pos()+bytes.size()>release.size || file->write(bytes)!=bytes.size()){r->abort();return;}
    hash->addData(bytes);
    const auto percent=file->pos()*100/release.size;
    if(percent!=progress){
      progress=int(percent);
      refreshIndicator();
      if(dialog)status->setText(QString("Descargando… %1 %").arg(percent));
    }
  });
  connect(r,&QNetworkReply::finished,this,[this,r,file,hash,temp]{
    working=false;
    state=State::Available;
    const bool ok=r->error()==QNetworkReply::NoError && file->flush() &&
        file->pos()==release.size && hash->result().toHex()==release.sha;
    file->close();
    if(!ok){showState("Descarga incompleta o no verificada. Se conserva la versión actual.");return;}
    if(blocked()){showState("Hay trabajo en curso. Termínalo y vuelve a intentar la actualización.");return;}
    if(apply(temp->path()))temp->setAutoRemove(false);
  });
}
bool Manager::apply(QString dir){
  QProcess process;
  process.setWorkingDirectory(dir);
  const auto pid=QString::number(QCoreApplication::applicationPid());
#ifdef Q_OS_WIN
  QFile script(":/update-windows.ps1");
  auto env=QProcessEnvironment::systemEnvironment();
  env.insert("DOCAP_UPDATE_DIR",QDir::toNativeSeparators(dir));
  env.insert("DOCAP_UPDATE_PID",pid);env.insert("DOCAP_UPDATE_SHA",QString::fromLatin1(release.sha));
  env.remove("DOCAP_TEST_NO_RESTART");
  process.setProcessEnvironment(env);
  process.setProgram(qEnvironmentVariable("SystemRoot")+"/System32/WindowsPowerShell/v1.0/powershell.exe");
  const QStringList args={"-NoProfile","-NonInteractive","-WindowStyle","Hidden","-Command"};
#else
  QFile script(":/update-linux.sh");
  process.setProgram("/bin/sh");
  const QStringList args={"-c"};
#endif
  if(!script.open(QIODevice::ReadOnly)){showState("No se encontró el instalador.");return false;}
  QStringList command=args;command<<QString::fromUtf8(script.readAll());
#ifndef Q_OS_WIN
  command<<"docapture-update"<<dir<<QCoreApplication::applicationFilePath()<<pid<<QString::fromLatin1(release.sha);
#endif
  process.setArguments(command);
  if(!process.startDetached()){showState("No se pudo abrir el instalador.");return false;}
  qApp->quit();
  return true;
}
}
