#include "formats.h"
#ifdef Q_OS_WIN
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
static QImage heif(const QString &path){
  using Microsoft::WRL::ComPtr;
  struct Apartment {
    HRESULT status=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    ~Apartment(){if(SUCCEEDED(status)) CoUninitialize();}
  } apartment;
  ComPtr<IWICImagingFactory> factory;
  ComPtr<IWICBitmapDecoder> decoder;
  ComPtr<IWICBitmapFrameDecode> frame;
  ComPtr<IWICFormatConverter> converter;
  UINT w=0,h=0;
  if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(factory.GetAddressOf()))) ||
     FAILED(factory->CreateDecoderFromFilename(path.toStdWString().c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder)) ||
     FAILED(decoder->GetFrame(0,&frame)) || FAILED(frame->GetSize(&w,&h)) ||
     !w || !h || quint64(w)*h>64000000 || FAILED(factory->CreateFormatConverter(&converter)) ||
     FAILED(converter->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom))) return {};
  QImage img(w,h,QImage::Format_RGBA8888);
  if(img.isNull() || FAILED(converter->CopyPixels(nullptr,UINT(img.bytesPerLine()),UINT(img.sizeInBytes()),img.bits()))) return {};
  return img;
}
#else
#include <libheif/heif.h>
static QImage heif(const QString &path){
  static QLibrary library("heif",1);
#define HEIF_FN(name) auto name=reinterpret_cast<decltype(&::name)>(library.resolve(#name)); if(!name) return {}
  HEIF_FN(heif_context_alloc);
  HEIF_FN(heif_context_free);
  HEIF_FN(heif_context_read_from_file);
  HEIF_FN(heif_context_get_primary_image_handle);
  HEIF_FN(heif_image_handle_release);
  HEIF_FN(heif_image_handle_get_width);
  HEIF_FN(heif_image_handle_get_height);
  HEIF_FN(heif_decode_image);
  HEIF_FN(heif_image_release);
  HEIF_FN(heif_image_get_plane_readonly);
  HEIF_FN(heif_image_get_width);
  HEIF_FN(heif_image_get_height);
#undef HEIF_FN
  auto ctx=heif_context_alloc();
  if(!ctx) return {};
  auto release=qScopeGuard([&]{heif_context_free(ctx);});
  heif_image_handle *handle=nullptr;
  if(heif_context_read_from_file(ctx,QFile::encodeName(path).constData(),nullptr).code ||
     heif_context_get_primary_image_handle(ctx,&handle).code) return {};
  auto drop=qScopeGuard([&]{heif_image_handle_release(handle);});
  int w=heif_image_handle_get_width(handle),h=heif_image_handle_get_height(handle);
  if(w<=0 || h<=0 || qint64(w)*h>64000000) return {};
  heif_image *decoded=nullptr;
  if(heif_decode_image(handle,&decoded,heif_colorspace_RGB,heif_chroma_interleaved_RGBA,nullptr).code) return {};
  auto done=qScopeGuard([&]{heif_image_release(decoded);});
  int stride=0;
  auto pixels=heif_image_get_plane_readonly(decoded,heif_channel_interleaved,&stride);
  w=heif_image_get_width(decoded,heif_channel_interleaved);
  h=heif_image_get_height(decoded,heif_channel_interleaved);
  if(!pixels || w<=0 || h<=0 || qint64(w)*h>64000000 || stride<4*w) return {};
  return QImage(pixels,w,h,stride,QImage::Format_RGBA8888).copy();
}
#endif
QImage Formats::read(QString path,QString &error){
  QImageReader reader(path);
  reader.setAutoTransform(true);
  auto img=reader.read();
  if(!img.isNull()) return img;
  error=reader.errorString();
  auto ext=QFileInfo(path).suffix().toLower();
  if(ext!="heic" && ext!="heif") return {};
#ifdef Q_OS_WIN
  error="Comprueba el archivo, el límite de 64 Mpx y las extensiones HEIF y HEVC de Windows.";
#else
  error="Comprueba el archivo, el límite de 64 Mpx y la disponibilidad de libheif con decodificador HEVC.";
#endif
  img=heif(path);
  if(!img.isNull()) error.clear();
  return img;
}

bool Formats::write(QIODevice &device,const QImage &image,QString ext){
  if(image.isNull() || !device.isWritable()) return false;
  ext=ext.toLower();
  if(ext=="pdf"){
    QPdfWriter pdf(&device);
    pdf.setResolution(72);
    if(!pdf.setPageSize(QPageSize(image.size(),QString(),QPageSize::ExactMatch)) ||
       !pdf.setPageMargins(QMarginsF())) return false;
    QPainter painter(&pdf);
    if(!painter.isActive()) return false;
    painter.setRenderHint(QPainter::LosslessImageRendering);
    painter.drawImage(QRect(0,0,pdf.width(),pdf.height()),image);
    return painter.end();
  }
  if(ext=="png") return image.save(&device,"PNG");
  if(ext=="webp") return image.save(&device,"WEBP",100);
  if(ext!="jpg" && ext!="jpeg") return false;
  QImage flat(image.size(),QImage::Format_RGB32);
  if(flat.isNull())return false;
  flat.fill(Qt::white);
  QPainter p(&flat);p.drawImage(0,0,image);p.end();
  return flat.save(&device,"JPEG",95);
}
bool Formats::check(){
  QImage im(180,100,QImage::Format_ARGB32);
  im.fill(QColor(48,128,240,150));
  for(QString ext:{"png","jpg","webp","pdf"}){
    QBuffer buffer;
    if(!buffer.open(QIODevice::WriteOnly) || !write(buffer,im,ext)) return false;
    if(ext=="pdf"){
      if(!buffer.data().startsWith("%PDF-") || !buffer.data().contains("%%EOF")) return false;
    } else {
      auto back=QImage::fromData(buffer.data());
      if(back.size()!=im.size() || (ext!="jpg" && back.pixelColor(0,0)!=im.pixelColor(0,0))) return false;
    }
  }
  return true;
}
