#include "core/report.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <map>

namespace ulpscope {

namespace {
QString q(const std::string &s) { return QString::fromStdString(s); }
const char *kClassKeys[5] = {"zero", "normal", "subnormal", "infinity", "nan"};
} // namespace

std::string reportToJson(const std::vector<FunctionSummary> &rows,
                         const std::string &library, uint64_t toleranceUlp) {
  QJsonArray fns;
  for (const FunctionSummary &r : rows) {
    QJsonObject o{{"symbol", q(r.symbol)},  {"reference", q(r.baseName)},
                  {"format", q(r.format)},  {"abi", q(r.callConv)},
                  {"ok", r.ok},             {"sampled", r.sampled},
                  {"inputs", qint64(r.total)},
                  {"mismatches", qint64(r.mismatchCount)},
                  {"max_ulp", qint64(r.maxUlp)},
                  {"rms_ulp", r.rmsUlp}};
    if (!r.error.empty())
      o["error"] = q(r.error);
    QJsonObject perClass;
    for (int i = 0; i < 5; ++i)
      perClass[kClassKeys[i]] = qint64(r.mismatchesPerClass[i]);
    o["mismatches_by_class"] = perClass;
    fns.append(o);
  }
  const QJsonObject root{{"tool", "ulpscope"},
                         {"version", 1},
                         {"library", q(library)},
                         {"tolerance_ulp", qint64(toleranceUlp)},
                         {"functions", fns}};
  return QJsonDocument(root).toJson(QJsonDocument::Indented).toStdString();
}

bool reportFromJson(const std::string &text, std::vector<FunctionSummary> *rows,
                    std::string *error) {
  QJsonParseError pe;
  const QJsonDocument doc =
      QJsonDocument::fromJson(QByteArray::fromStdString(text), &pe);
  if (doc.isNull() || !doc.isObject() ||
      doc.object()["tool"].toString() != QLatin1String("ulpscope")) {
    if (error)
      *error = doc.isNull() ? pe.errorString().toStdString()
                            : "not an ulpscope report";
    return false;
  }
  rows->clear();
  for (const QJsonValue &v : doc.object()["functions"].toArray()) {
    const QJsonObject o = v.toObject();
    FunctionSummary s;
    s.symbol = o["symbol"].toString().toStdString();
    s.baseName = o["reference"].toString().toStdString();
    s.format = o["format"].toString().toStdString();
    s.callConv = o["abi"].toString().toStdString();
    s.ok = o["ok"].toBool();
    s.sampled = o["sampled"].toBool();
    s.error = o["error"].toString().toStdString();
    s.total = uint64_t(o["inputs"].toInteger());
    s.mismatchCount = uint64_t(o["mismatches"].toInteger());
    s.maxUlp = uint64_t(o["max_ulp"].toInteger());
    s.rmsUlp = o["rms_ulp"].toDouble();
    const QJsonObject pc = o["mismatches_by_class"].toObject();
    for (int i = 0; i < 5; ++i)
      s.mismatchesPerClass[i] = uint64_t(pc[kClassKeys[i]].toInteger());
    rows->push_back(s);
  }
  return true;
}

std::vector<Regression> findRegressions(const std::vector<FunctionSummary> &base,
                                        const std::vector<FunctionSummary> &current) {
  std::map<std::string, const FunctionSummary *> before;
  for (const auto &b : base)
    before[b.symbol] = &b;

  std::vector<Regression> out;
  std::map<std::string, bool> seen;
  for (const auto &c : current) {
    seen[c.symbol] = true;
    const auto it = before.find(c.symbol);
    const FunctionSummary *b = it == before.end() ? nullptr : it->second;
    if (!c.ok) {
      if (!b || b->ok)
        out.push_back({c.symbol, "does not run: " + c.error});
      continue;
    }
    if (!b || !b->ok) {
      if (c.mismatchCount)
        out.push_back({c.symbol, "new, with " + std::to_string(c.mismatchCount) +
                                     " mismatches"});
      continue;
    }
    // c.mis / c.total > b.mis / b.total, without division.
    if (c.mismatchCount * b->total > b->mismatchCount * c.total)
      out.push_back({c.symbol, "mismatches " + std::to_string(b->mismatchCount) +
                                   "/" + std::to_string(b->total) + " -> " +
                                   std::to_string(c.mismatchCount) + "/" +
                                   std::to_string(c.total)});
    if (c.maxUlp > b->maxUlp)
      out.push_back({c.symbol, "max error " + std::to_string(b->maxUlp) +
                                   " -> " + std::to_string(c.maxUlp) + " ULP"});
  }
  for (const auto &b : base)
    if (b.ok && !seen.count(b.symbol))
      out.push_back({b.symbol, "missing"});
  return out;
}

} // namespace ulpscope
