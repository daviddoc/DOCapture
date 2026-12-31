#pragma once
#include "lens.h"
#include <algorithm>

namespace OcrLens {
using Rows=QList<QList<int>>;
using Grid=QList<QStringList>;

inline int lineHeight(const QList<Word>& words,const Rows &rows){
  QList<int> heights;
  for(const auto &row:rows)for(int i:row)heights.append(words[i].rect.height());
  if(heights.empty())return 1;
  auto mid=heights.begin()+heights.size()/2;
  std::nth_element(heights.begin(),mid,heights.end());
  return *mid;
}

// Shared whitespace between word boxes separates columns even when a row
// has no text in one of the cells. Coordinates stay in the OCR image.
inline QList<int> gutters(const QList<Word>& words,const Rows &rows,double gap){
  QList<QPair<int,int>> spans;
  for(const auto &row:rows)for(int i:row){
    const auto &r=words[i].rect;
    spans.append({r.left(),r.right()+1});
  }
  std::sort(spans.begin(),spans.end());
  QList<int> cuts;
  int edge=-1;
  for(auto span:spans){
    if(edge>=0 && span.first-edge>=gap)cuts.append(edge+(span.first-edge)/2);
    edge=qMax(edge,span.second);
  }
  return cuts;
}
inline int columnAt(const QList<int>& cuts,int x){
  return int(std::upper_bound(cuts.cbegin(),cuts.cend(),x)-cuts.cbegin());
}
inline QList<Rows> columns(const QList<Word>& words,const Rows &rows){
  if(rows.size()<2)return {rows};
  auto cuts=gutters(words,rows,qMax(8.,lineHeight(words,rows)*1.45));
  if(cuts.isEmpty() || cuts.size()>31)return {rows};
  QList<Rows> result(cuts.size()+1);
  for(const auto &row:rows){
    int prev=-1;
    for(int id:row){
      int col=columnAt(cuts,words[id].rect.center().x());
      if(prev!=col)result[col].append(QList<int>{});
      result[col].last().append(id);
      prev=col;
    }
  }
  return result;
}
// Separate a spanning heading from the multi-column body when the title
// is the only row bridging a gutter.
inline QList<Rows> reading(const QList<Word>& words,const Rows &rows){
  auto groups=columns(words,rows);
  if(groups.size()==1 && rows.size()>=3){
    auto body=columns(words,rows.mid(1));
    if(body.size()>=2 && body[0].size()>=2 && body[1].size()>=2){
      body.prepend(Rows{rows.first()});
      return body;
    }
  }
  return groups;
}
inline Grid grid(const QList<Word>& words,const Rows &rows,double spacing){
  if(rows.empty() || rows.size()>3000)return {};
  const double gap=qMax(3.,lineHeight(words,rows)*spacing);
  auto cuts=gutters(words,rows,gap);
  // A merged title may bridge every gutter. Require two complete body rows
  // before inferring columns, and never split the title into different cells.
  bool spanning=false;
  if(cuts.isEmpty() && rows.size()>=3 && !rows.first().isEmpty()){
    const auto body=rows.mid(1);
    auto candidate=gutters(words,body,gap);
    if(!candidate.isEmpty() && candidate.size()<=99 &&
       rows.size()*(candidate.size()+1)<=40000){
      int support=0;
      for(const auto &row:body){
        QSet<int> seen;
        for(int id:row)seen.insert(columnAt(candidate,words[id].rect.center().x()));
        if(seen.size()==candidate.size()+1 && ++support==2)break;
      }
      if(support>=2){
        cuts=std::move(candidate);
        spanning=true;
      }
    }
  }
  if(cuts.size()>99 || rows.size()*(cuts.size()+1)>40000)return {};
  Grid result;
  for(const auto &row:rows){
    QStringList cells(cuts.size()+1);
    for(int id:row){
      auto &cell=cells[spanning && result.isEmpty()?0:columnAt(cuts,words[id].rect.center().x())];
      if(!cell.isEmpty())cell+=' ';
      cell+=words[id].text;
    }
    result.append(cells);
  }
  return result;
}
enum class Format { TSV, CSV, Markdown };
inline QString serialize(const Grid &data,Format format,bool header=true){
  if(data.empty())return {};
  QStringList lines;
  auto append=[&](QStringList cells){
    for(auto &cell:cells){
      if(format==Format::Markdown){
        cell.replace("\\","\\\\").replace("|","\\|").replace("\n","<br>");
      }else{
        if(format==Format::TSV)cell.replace('\t',' ').replace('\r',' ').replace('\n',' ');
        auto trimmed=cell.trimmed();
        if(!trimmed.isEmpty() && QString("=+-@").contains(trimmed[0])){
          bool numeric=false;
          trimmed.toDouble(&numeric);
          if(!numeric)cell.prepend(QChar(39));
        }
        if(format==Format::CSV)cell="\""+cell.replace("\"","\"\"")+"\"";
      }
    }
    if(format==Format::Markdown)lines<<"| "+cells.join(" | ")+" |";
    else lines<<cells.join(format==Format::CSV?',':'\t');
  };
  if(format==Format::Markdown){
    append(header?data.first():QStringList(data.first().size()));
    append(QStringList(data.first().size(),"---"));
  }
  for(int i=(format==Format::Markdown && header)?1:0;i<data.size();++i)append(data.at(i));
  return lines.join(format==Format::CSV?"\r\n":"\n");
}
}
