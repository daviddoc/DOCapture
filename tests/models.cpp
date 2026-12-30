#include "theme.h"
#include "models.h"
#include "texttools.h"
#include <QtNetwork>
#include <QtWidgets>
#define REQUIRE(c) do { if(!(c)){qCritical()<<"Failed at"<<__LINE__<<#c;return 1;} }while(false)

int main(int argc,char **argv){
  QApplication app(argc,argv);
  Theme::apply(0);
  QTemporaryDir tmp;
  REQUIRE(tmp.isValid());
  QSettings cfg(tmp.filePath("capture.ini"),QSettings::IniFormat);
  QSet<QString> keys;
  int best=0;
  Models::Entry spanish;
  for(const auto &m:Models::catalog()){
    REQUIRE(QRegularExpression("^[a-z_]+$").match(m.code).hasMatch());
    REQUIRE(m.sha.size()==64 && QByteArray::fromHex(m.sha).toHex()==m.sha);
    REQUIRE(m.size>0 && m.size<100000000 && !m.name.isEmpty());
    REQUIRE(m.url().scheme()=="https" && m.url().host()=="raw.githubusercontent.com");
    REQUIRE(!keys.contains(m.kind+m.code));keys.insert(m.kind+m.code);
    if(m.kind=="best"){best++;if(m.code=="spa")spanish=m;}
  }
  REQUIRE(best==123 && keys.size()==125);
  REQUIRE(Models::label("spa+eng")=="Español + Inglés");
  auto sample=spanish;
  QByteArray original="fixture";
  sample.size=original.size();
  sample.sha=QCryptographicHash::hash(original,QCryptographicHash::Sha256).toHex();
  auto put=[&](QByteArray bytes){
    QBuffer b(&bytes);b.open(QIODevice::ReadOnly);
    return Models::install(sample,cfg,b);
  };
  REQUIRE(put(original).isEmpty());
  for(auto invalid:{QByteArray("short"),QByteArray("corrupt"),QByteArray("too long")}){
    REQUIRE(!put(invalid).isEmpty());
    QFile restored(sample.path(cfg));REQUIRE(restored.open(QIODevice::ReadOnly));
    REQUIRE(restored.readAll()==original);
  }
  REQUIRE(QFile::remove(sample.path(cfg)));
  REQUIRE(!Models::stage(cfg,{"../outside"},"",tmp.path(),false,false).isEmpty());
  QByteArray ids="eng\nosd\n";
  bool checked=false;
  QTimer::singleShot(0,&app,[&]{
    auto dlg=qobject_cast<QDialog*>(app.activeModalWidget());
    if(!dlg){app.exit(1);return;}
    auto table=dlg->findChild<QTreeWidget*>();
    auto search=dlg->findChild<QLineEdit*>();
    if(table&&search){
      if(app.arguments().contains("--preview"))dlg->grab().save("models.png");
      search->setText("frances");
      checked=table->topLevelItemCount()==2&&table->topLevelItem(0)->text(0).endsWith("fra")&&table->topLevelItem(1)->text(0).endsWith("frm");
      search->setText("nonexistent");
      checked=checked && table->topLevelItemCount()==0;
    }
    dlg->reject();
  });
  TextTools::manageModels(nullptr,cfg,ids);
  REQUIRE(checked);
  qInfo()<<"Catalog, search, partial/corrupt/oversized imports and rollback OK";
  if(!app.arguments().contains("--live"))return 0;
  // Opt-in network integration. CI defaults to an isolated local fixture.
  if(qEnvironmentVariableIsSet("HTTPS_PROXY")){
    QUrl p(qEnvironmentVariable("HTTPS_PROXY"));
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy,p.host(),p.port(8080)));
  }
  if(qEnvironmentVariableIsSet("SSL_CERT_FILE")){
    auto tls=QSslConfiguration::defaultConfiguration();
    tls.addCaCertificates(qEnvironmentVariable("SSL_CERT_FILE"));
    QSslConfiguration::setDefaultConfiguration(tls);
  }
  QTimer guard;
  QObject::connect(&guard,&QTimer::timeout,[]{
    if(auto msg=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())){
      qCritical()<<msg->text();msg->reject();
    }
  });
  guard.start(150);
  auto error=Models::download(spanish,cfg,nullptr);
  if(!error.isEmpty())qCritical()<<error;
  REQUIRE(error.isEmpty()&&spanish.installed(cfg));
  cfg.setValue("ocr/models/spa","best");
  REQUIRE(TextTools::run(nullptr,cfg,"tesseract",{"--list-langs"},{},ids,"Listando idiomas"));
  REQUIRE(Models::options(cfg,ids).contains("spa+eng"));
  QImage image(1050,110,QImage::Format_RGB32);image.fill(Qt::white);
  QPainter painter(&image);painter.setFont(QFont("DejaVu Sans",34));
  painter.drawText(image.rect(),Qt::AlignCenter,"Educación y formación 2026");painter.end();
  QByteArray data,output;
  QBuffer buffer(&data);buffer.open(QIODevice::WriteOnly);
  REQUIRE(image.save(&buffer,"PNG"));
  REQUIRE(TextTools::run(nullptr,cfg,"tesseract",{"stdin","stdout","-l","spa+eng","--psm","7"},data,output,"OCR"));
  qInfo().noquote()<<QString::fromUtf8(output);
  REQUIRE(QString::fromUtf8(output).contains("Educación y formación 2026"));
  return 0;
}
