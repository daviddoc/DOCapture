#pragma once
#include "chooser.h"
#include "dialogs.h"

namespace Profiles {
// Portable settings are allowlisted. Executables, private paths and service
// credentials never enter a profile, including when reading an untrusted file.
inline const QMap<QString,QVariant> &defaults(){
  static const QMap<QString,QVariant> fields={
    {"guides",true},{"grid",true},{"labels",false},{"groupTools",true},
    {"icons",20},{"width",6},{"gap",16},{"delay",0},{"cursor",false},
    {"region",true},{"loupeMarker",0},{"lens/rectangle",true},{"lens/join",false},
    {"text/large",false},{"export/format",0},{"inspectorWidth",0}
  };
  return fields;
}
inline QJsonObject snapshot(QSettings &cfg,const QString &letters){
  QJsonObject obj{{"format","DOCapture.profile.1"}};
  for(auto it=defaults().begin();it!=defaults().end();++it){
    auto value=cfg.value(it.key(),it.value());
    obj[it.key()]=it.value().typeId()==QMetaType::Bool?QJsonValue(value.toBool()):QJsonValue(value.toInt());
  }
  if(obj.value("export/format").toInt()==3)obj["export/format"]=0;
  QJsonArray keys;
  for(int i=0;i<letters.size();++i)keys.append(cfg.value("keys/"+QString::number(i),letters.mid(i,1)).toString());
  obj["keys"]=keys;
  return obj;
}
inline void extendKeys(QJsonObject &obj,const QString &letters){
  if(obj.value("export/format").toInt()==3)obj["export/format"]=0;
  auto keys=obj.value("keys").toArray();
  if(letters.size()!=17 || keys.size()!=15)return;
  for(int i=15;i<17;++i){
    auto key=letters.mid(i,1);
    keys.append(keys.contains(key)?QString(""):key);
  }
  obj["keys"]=keys;
}
inline bool valid(const QJsonObject &obj,int count){
  if(obj.value("format").toString()!="DOCapture.profile.1")return false;
  auto keys=obj.value("keys").toArray();
  if(keys.size()!=count)return false;
  QSet<QString> assigned;
  for(auto v:keys){
    if(!v.isString())return false;
    auto key=v.toString();
    if(key.isEmpty())continue;
    if(key.size()!=1 || key[0]<'A' || key[0]>'Z' || assigned.contains(key))return false;
    assigned.insert(key);
  }
  const QMap<QString,QPair<int,int>> range={{"icons",{16,32}},{"width",{1,36}},{"gap",{0,500}},
    {"delay",{0,60}},{"loupeMarker",{0,2}},{"export/format",{0,2}},{"inspectorWidth",{0,16384}}};
  for(auto key:defaults().keys()){
    if(!range.contains(key)){if(!obj.value(key).isBool())return false;}
    else {
      int n=obj.value(key).toInt(-1);
      if(n<range[key].first || n>range[key].second)return false;
    }
  }
  return true;
}
inline bool manage(QWidget *owner,QSettings &cfg,const QString &letters){
  QDialog d(owner);
  auto root=Dialogs::root(d,"Perfiles de trabajo",540,425);
  root->addWidget(Dialogs::label("Guarda el aspecto del editor, los atajos de herramientas y las opciones básicas de captura, OCR y exportación. Los motores externos y las rutas son locales."));
  QListWidget list;list.setAccessibleName("Perfiles guardados");root->addWidget(&list,1);
  auto bank=QJsonDocument::fromJson(cfg.value("profileBank").toByteArray()).object();
  auto update=[&](QString selected){
    cfg.setValue("profileBank",QJsonDocument(bank).toJson(QJsonDocument::Compact));
    list.clear();list.addItems(bank.keys());list.setCurrentRow(qMax(0,bank.keys().indexOf(selected)));
  };
  update({});
  auto add=[&](QJsonObject obj,QString suggestion){
    auto name=QInputDialog::getText(&d,"Guardar perfil","Nombre",QLineEdit::Normal,suggestion).trimmed().left(80);
    if(name.isEmpty())return;
    if(bank.contains(name) && QMessageBox::question(&d,"Perfil","¿Sustituir el perfil existente?",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
    bank.insert(name,obj);update(name);
  };
  auto actions=new QHBoxLayout;root->addLayout(actions);
  auto button=[&](QString name,auto fn){
    auto b=new QPushButton(name);actions->addWidget(b);b->setAutoDefault(false);
    QObject::connect(b,&QPushButton::clicked,&d,fn);return b;
  };
  button("Guardar actual…",[&]{add(snapshot(cfg,letters),{});});
  button("Importar…",[&]{
    auto path=Chooser::getOpenFileName(&d,"Importar perfil",{},"Perfil (*.json)");
    if(path.isEmpty())return;
    QFile file(path);
    QJsonObject obj;
    if(file.open(QIODevice::ReadOnly) && file.size()<=65536)obj=QJsonDocument::fromJson(file.readAll()).object();
    extendKeys(obj,letters);
    if(!valid(obj,letters.size())){QMessageBox::warning(&d,"Perfil","Formato, valores o atajos incompatibles.");return;}
    auto filtered=snapshot(cfg,letters);
    for(auto key:filtered.keys())filtered[key]=obj.value(key);
    add(filtered,QFileInfo(path).completeBaseName());
  });
  auto save=button("Exportar…",[&]{
    if(!list.currentItem())return;
    auto path=Chooser::getSaveFileName(&d,"Exportar perfil","DOCapture.json","Perfil (*.json)");
    if(path.isEmpty())return;
    if(!path.endsWith(".json",Qt::CaseInsensitive)){
      path+=".json";
      if(QFile::exists(path) && QMessageBox::question(&d,"Perfil","¿Reemplazar el archivo?")!=QMessageBox::Yes)return;
    }
    QSaveFile file(path);
    auto bytes=QJsonDocument(bank.value(list.currentItem()->text()).toObject()).toJson();
    if(!file.open(QIODevice::WriteOnly)||file.write(bytes)!=bytes.size()||!file.commit())
      QMessageBox::warning(&d,"Perfil","Error al guardar el archivo.");
  });
  auto remove=button("Eliminar",[&]{
    if(list.currentItem() && QMessageBox::question(&d,"Perfil","¿Eliminar el perfil seleccionado?",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes){
      bank.remove(list.currentItem()->text());update({});
    }
  });
  auto buttons=Dialogs::footer(d,root,"Aplicar perfil",false);
  auto enable=[&]{
    bool yes=list.currentItem()!=nullptr;
    save->setEnabled(yes);remove->setEnabled(yes);
    buttons->button(QDialogButtonBox::Ok)->setEnabled(yes);
  };
  QObject::connect(&list,&QListWidget::currentRowChanged,&d,enable);enable();
  QObject::connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);
  if(!d.exec() || !list.currentItem())return false;
  auto profile=bank.value(list.currentItem()->text()).toObject();
  extendKeys(profile,letters);
  if(!valid(profile,letters.size())){QMessageBox::warning(owner,"Perfil","El perfil ya no es compatible.");return false;}
  for(auto key:defaults().keys())cfg.setValue(key,profile.value(key).toVariant());
  auto keys=profile.value("keys").toArray();
  for(int i=0;i<keys.size();++i)cfg.setValue("keys/"+QString::number(i),keys.at(i).toString());
  return true;
}
}
