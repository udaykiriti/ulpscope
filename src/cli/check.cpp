// ulpscope-check: the headless form of the library sweep, for CI.
//
//   ulpscope-check libfoo.so                     fail on any mismatch
//   ulpscope-check libfoo.so --baseline old.json fail only on regressions
//   ulpscope-check new.so --compare old.so       side by side, fail on regressions
//
// Exit status: 0 pass, 1 mismatches or regressions, 2 usage or load error.
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>

#include <cstdio>
#include <map>

#include "core/dynlib.h"
#include "core/mpfrref.h"
#include "core/report.h"
#include "core/sweep.h"

using namespace ulpscope;

namespace {

// Same rule as the GUI's sweep: a reference we can compute and an arity we know.
std::vector<std::string> sweepable(const std::string &path, std::string *err) {
  std::vector<std::string> out;
  for (const std::string &s : listElfSymbols(path, err))
    if (!MpfrRef::resolveBase(s).empty() && DynamicLibrary::inferArgCount(s) > 0)
      out.push_back(s);
  return out;
}

bool parseU64(const QString &s, uint64_t *out) {
  bool ok = false;
  *out = s.toULongLong(&ok, 0); // base 0: accepts 0x...
  return ok;
}

std::string cell(const FunctionSummary &r) {
  if (!r.ok)
    return "error";
  char buf[64];
  std::snprintf(buf, sizeof buf, "%llu/%llu, %llu ULP",
                (unsigned long long)r.mismatchCount, (unsigned long long)r.total,
                (unsigned long long)r.maxUlp);
  return buf;
}

int fail(const QString &msg) {
  std::fprintf(stderr, "ulpscope-check: %s\n", qPrintable(msg));
  return 2;
}

} // namespace

int main(int argc, char **argv) {
  QCoreApplication app(argc, argv);
  app.setApplicationName(QStringLiteral("ulpscope-check"));
  app.setApplicationVersion(QStringLiteral("0.2.0"));

  QCommandLineParser p;
  p.setApplicationDescription(QStringLiteral(
      "Check every function in a math library against a correctly rounded "
      "MPFR reference.\nExit status: 0 pass, 1 mismatches or regressions, 2 error."));
  p.addHelpOption();
  p.addVersionOption();
  p.addPositionalArgument(QStringLiteral("library"), QStringLiteral("The .so to check."));
  p.addPositionalArgument(QStringLiteral("symbols"),
                          QStringLiteral("Functions to check (default: all with a reference)."),
                          QStringLiteral("[symbol...]"));
  const QCommandLineOption tol(QStringLiteral("tolerance"),
                               QStringLiteral("Largest ULP error still counted as a pass (default 0)."),
                               QStringLiteral("ulp"), QStringLiteral("0"));
  const QCommandLineOption format(QStringLiteral("format"),
                                  QStringLiteral("Format for names that do not imply one, such as sinf (e4m3, e5m2, f16, bf16, f32, f64; default bf16)."),
                                  QStringLiteral("name"));
  const QCommandLineOption sample(QStringLiteral("sample"),
                                  QStringLiteral("Scan N seeded random inputs per function instead of every one."),
                                  QStringLiteral("n"));
  const QCommandLineOption range(QStringLiteral("range"),
                                 QStringLiteral("Scan bit patterns [lo, hi), e.g. 0x3f800000:0x40000000."),
                                 QStringLiteral("lo:hi"));
  const QCommandLineOption seed(QStringLiteral("seed"),
                                QStringLiteral("Seed for --sample."), QStringLiteral("n"));
  const QCommandLineOption json(QStringLiteral("json"),
                                QStringLiteral("Write the report as JSON ('-' for stdout)."),
                                QStringLiteral("file"));
  const QCommandLineOption baseline(QStringLiteral("baseline"),
                                    QStringLiteral("Fail only on regressions against this JSON report."),
                                    QStringLiteral("file"));
  const QCommandLineOption compare(QStringLiteral("compare"),
                                   QStringLiteral("Check another build too, show both side by side, and fail if this one is worse."),
                                   QStringLiteral("library"));
  const QCommandLineOption threads(QStringLiteral("threads"),
                                   QStringLiteral("Worker threads (default: all cores)."),
                                   QStringLiteral("n"));
  p.addOptions({tol, format, sample, range, seed, json, baseline, compare, threads});
  p.process(app);

  const QStringList pos = p.positionalArguments();
  if (pos.isEmpty())
    return fail(QStringLiteral("no library given; see --help"));
  if (p.isSet(baseline) && p.isSet(compare))
    return fail(QStringLiteral("--baseline and --compare cannot be combined"));
  if (p.isSet(sample) && p.isSet(range))
    return fail(QStringLiteral("--sample and --range cannot be combined"));

  ScanConfig cfg;
  if (!parseU64(p.value(tol), &cfg.toleranceUlp))
    return fail(QStringLiteral("bad --tolerance"));
  if (p.isSet(format)) {
    const int i = FloatFormat::indexByName(qPrintable(p.value(format)));
    if (i < 0)
      return fail(QStringLiteral("unknown --format ") + p.value(format));
    cfg.fmt = FloatFormat::all()[i];
  }
  if (p.isSet(sample)) {
    if (!parseU64(p.value(sample), &cfg.sampleCount) || cfg.sampleCount == 0)
      return fail(QStringLiteral("bad --sample"));
    cfg.mode = ScanMode::Random;
  }
  if (p.isSet(range)) {
    const QStringList lh = p.value(range).split(QLatin1Char(':'));
    if (lh.size() != 2 || !parseU64(lh[0], &cfg.lo) || !parseU64(lh[1], &cfg.hi) ||
        cfg.hi <= cfg.lo)
      return fail(QStringLiteral("bad --range, want lo:hi with lo < hi"));
    cfg.mode = ScanMode::Range;
  }
  if (p.isSet(seed) && !parseU64(p.value(seed), &cfg.seed))
    return fail(QStringLiteral("bad --seed"));
  if (p.isSet(threads)) {
    uint64_t n = 0;
    if (!parseU64(p.value(threads), &n))
      return fail(QStringLiteral("bad --threads"));
    cfg.threads = int(n);
  }

  // Absolute, or dlopen would search the system paths for a bare file name.
  const std::string lib = QFileInfo(pos[0]).absoluteFilePath().toStdString();
  std::vector<std::string> symbols;
  for (int i = 1; i < pos.size(); ++i)
    symbols.push_back(pos[i].toStdString());
  std::string err;
  if (symbols.empty()) {
    symbols = sweepable(lib, &err);
    if (symbols.empty())
      return fail(QString::fromStdString(
          err.empty() ? lib + ": no functions with a known reference" : err));
  }

  auto sweep = [&](const std::string &path, std::vector<FunctionSummary> *rows) {
    *rows = LibrarySweep::run(path, symbols, cfg);
    // A load failure comes back as a single row with no symbol.
    return !(rows->size() == 1 && rows->front().symbol.empty());
  };

  std::vector<FunctionSummary> rows;
  if (!sweep(lib, &rows))
    return fail(QString::fromStdString(rows.front().error));

  std::vector<FunctionSummary> base;
  const bool gate = p.isSet(baseline) || p.isSet(compare);
  if (p.isSet(baseline)) {
    QFile f(p.value(baseline));
    if (!f.open(QIODevice::ReadOnly))
      return fail(QStringLiteral("cannot read ") + p.value(baseline));
    if (!reportFromJson(f.readAll().toStdString(), &base, &err))
      return fail(p.value(baseline) + QStringLiteral(": ") + QString::fromStdString(err));
  } else if (p.isSet(compare)) {
    if (!sweep(QFileInfo(p.value(compare)).absoluteFilePath().toStdString(), &base))
      return fail(QString::fromStdString(base.front().error));
  }

  if (p.isSet(json)) {
    const std::string text = reportToJson(rows, lib, cfg.toleranceUlp);
    if (p.value(json) == QLatin1String("-")) {
      std::fputs(text.c_str(), stdout);
    } else {
      QFile f(p.value(json));
      if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate) ||
          f.write(text.data(), qint64(text.size())) != qint64(text.size()))
        return fail(QStringLiteral("cannot write ") + p.value(json));
    }
  }
  // Keep stdout clean when the JSON goes there.
  FILE *out = p.value(json) == QLatin1String("-") ? stderr : stdout;

  int bad = 0;
  if (gate) {
    std::map<std::string, const FunctionSummary *> before;
    for (const auto &b : base)
      before[b.symbol] = &b;
    const char *other = p.isSet(compare) ? "other" : "baseline";
    std::fprintf(out, "%-24s %-6s %-28s %-28s\n", "function", "format", other, "this");
    for (const auto &r : rows) {
      const auto it = before.find(r.symbol);
      std::fprintf(out, "%-24s %-6s %-28s %-28s\n", r.symbol.c_str(), r.format.c_str(),
                   it == before.end() ? "-" : cell(*it->second).c_str(), cell(r).c_str());
    }
    const auto regs = findRegressions(base, rows);
    for (const auto &g : regs)
      std::fprintf(out, "REGRESSION %s: %s\n", g.symbol.c_str(), g.reason.c_str());
    bad = int(regs.size());
    std::fprintf(out, "%s: %d regression%s\n", bad ? "FAIL" : "PASS", bad, bad == 1 ? "" : "s");
  } else {
    std::fprintf(out, "%-24s %-6s %10s %12s %8s\n", "function", "format", "inputs",
                 "mismatches", "max ULP");
    for (const auto &r : rows) {
      if (!r.ok) {
        std::fprintf(out, "%-24s %-6s error: %s\n", r.symbol.c_str(), r.format.c_str(),
                     r.error.c_str());
        ++bad;
        continue;
      }
      std::fprintf(out, "%-24s %-6s %10llu %12llu %8llu%s\n", r.symbol.c_str(),
                   r.format.c_str(), (unsigned long long)r.total,
                   (unsigned long long)r.mismatchCount, (unsigned long long)r.maxUlp,
                   r.sampled ? "  (sampled)" : "");
      if (r.mismatchCount) {
        ++bad;
        const WorstCase &w = r.worst.front();
        std::fprintf(out, "    worst: input 0x%llx (%.9g) expected %.9g, got %.9g\n",
                     (unsigned long long)w.inputBits, w.input, w.expected, w.actual);
      }
    }
    std::fprintf(out, "%s: %d of %zu functions above %llu ULP or failing\n",
                 bad ? "FAIL" : "PASS", bad, rows.size(),
                 (unsigned long long)cfg.toleranceUlp);
  }
  return bad ? 1 : 0;
}
