#include "standby.h"
#include <random>
#include <ctime>
long metric(QByteArray name){
 QFile f("/proc/self/status");f.open(QIODevice::ReadOnly);
 for(auto l:f.readAll().split('\n'))if(l.startsWith(name))return l.simplified().split(' ')[1].toLong();
 return 0;
}
int main(int argc,char **argv){
 QCoreApplication app(argc,argv);Canvas c;Standby s;
 QImage im(3840,2160,QImage::Format_RGB32);im.fill(Qt::white);
 std::mt19937 gen(1);
 QString kind=argv[1];
 if(kind=="noise"||kind=="photo"){
  auto pixels=(quint32*)im.bits();
  for(int n=0;n<3840*2160;n++)pixels[n]=0xff000000|(gen()&(kind=="noise"?0xffffff:0xf8fcf8));
 }else for(int y=0;y<2160;y+=20)memset(im.scanLine(y),0,10000);
 c.page.image=std::move(im);
 auto hash=[&](){auto &a=c.page.image;return QCryptographicHash::hash(QByteArrayView((const char*)a.constBits(),a.sizeInBytes()),QCryptographicHash::Sha256);};
 auto old=hash();long base=metric("VmRSS:");auto start=clock();QElapsedTimer wall;wall.start();
 s.store(c);
 int i=0;
 for(;i<20000;i++){QCoreApplication::processEvents();if(s.idle())break;QThread::msleep(1);}
 auto peak=metric("VmHWM:"),end=metric("VmRSS:");auto cpu=(clock()-start)*1000./CLOCKS_PER_SEC;
 auto elapsed=wall.elapsed();auto packed=s.compressed();QElapsedTimer t;t.start();if(!s.restore(c))return 2;auto ms=t.elapsed();
 if(hash()!=old||i==20000)return 1;
 qInfo()<<kind<<"base_KiB"<<base<<"peak_KiB"<<peak<<"idle_KiB"<<end<<"elapsed_ms"<<elapsed<<"cpu_ms"<<cpu<<"restore_ms"<<ms<<"packed"<<packed;
}
