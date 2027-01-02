#include "updates.h"
#include <cstdio>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"Failed at %d\n",__LINE__);return 1;}}while(false)
int main(int argc,char **argv){
  QApplication app(argc,argv);
  QString error;
  CHECK(Updates::due(0,100));CHECK(Updates::due(100,99));
  CHECK(!Updates::due(100,21699));CHECK(Updates::due(100,21700));
  QString v="99.2.3",name=Updates::assetName(v);
  QString url="https://github.com/daviddoc/DOCapture/releases/download/v"+v+"/"+name;
  QJsonObject asset{{"name",name},{"browser_download_url",url},{"size",123},{"digest","sha256:"+QString(64,'a')}};
  QJsonObject data{{"draft",false},{"prerelease",false},{"tag_name","v"+v},{"body","Notas"}};
  auto parse=[&]{data["assets"]=QJsonArray{asset};return Updates::parse(QJsonDocument(data).toJson(),error);};
  CHECK(parse().version==v && error.isEmpty());
  data["draft"]=true;CHECK(parse().version.isEmpty());
  data["draft"]=false;data["prerelease"]=true;CHECK(parse().version.isEmpty());
  data["prerelease"]=false;data["tag_name"]="v0.1.0";CHECK(parse().version.isEmpty() && error.isEmpty());
  data["tag_name"]="v"+v;asset["browser_download_url"]="https://example.com/"+name;
  CHECK(parse().version.isEmpty() && !error.isEmpty());
  asset["browser_download_url"]=url;asset["size"]=0;CHECK(parse().version.isEmpty());
  asset["size"]=123;asset["digest"]="sha256:wrong";CHECK(parse().version.isEmpty());
  asset["digest"]="sha256:"+QString(64,'a')+"\n";CHECK(parse().version.isEmpty());
  Updates::Manager manager(nullptr);
  using Updates::State;
  QPushButton button;
  manager.attach(&button);
  CHECK(button.text().contains(DOCAPTURE_VERSION));
  Updates::renderIndicator(&button,State::Checking);CHECK(button.text().contains("Buscando"));
  Updates::renderIndicator(&button,State::Available,v);CHECK(button.text().contains(v) && button.property("available").toBool());
  Updates::renderIndicator(&button,State::Downloading,v,65);CHECK(button.text().contains("65 %"));
  Updates::renderIndicator(&button,State::Failed);CHECK(!button.property("available").toBool());
  Updates::renderIndicator(&button,State::Current);CHECK(button.text().contains("Al día"));
  button.click();app.processEvents();
  int dialogs=0;
  for(auto w:app.topLevelWidgets())if(w->isVisible() && w->windowTitle()=="Acerca de y actualizaciones")++dialogs;
  CHECK(dialogs==1);
  for(auto w:app.topLevelWidgets())w->close();
  return 0;
}
