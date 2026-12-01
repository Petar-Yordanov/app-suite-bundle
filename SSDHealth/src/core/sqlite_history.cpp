#include "sqlite_history.hpp"
#include <sqlite3.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <limits>
#include <chrono>
#include <string>
#include <type_traits>
#ifndef _WIN32
#include <sys/stat.h>
#endif

namespace ssd {
namespace {
std::int64_t millis(TimePoint t){return std::chrono::duration_cast<std::chrono::milliseconds>(t.time_since_epoch()).count();}
std::string textColumn(sqlite3_stmt* s,int index){auto t=sqlite3_column_text(s,index);return t?reinterpret_cast<const char*>(t):"";}
struct Statement {
    sqlite3_stmt* stmt{nullptr};
    Statement(sqlite3* db,const char* sql){if(sqlite3_prepare_v2(db,sql,-1,&stmt,nullptr)!=SQLITE_OK)throw std::runtime_error(sqlite3_errmsg(db));}
    ~Statement(){sqlite3_finalize(stmt);}
    Statement(const Statement&)=delete;
    void clear(){sqlite3_reset(stmt);sqlite3_clear_bindings(stmt);}
    void bind(int i,const std::string& s){sqlite3_bind_text(stmt,i,s.c_str(),static_cast<int>(s.size()),SQLITE_TRANSIENT);}
    void bind(int i,std::int64_t n){sqlite3_bind_int64(stmt,i,n);}
    void bind(int i,double n){sqlite3_bind_double(stmt,i,n);}
    void done(sqlite3* db){if(sqlite3_step(stmt)!=SQLITE_DONE)throw std::runtime_error(sqlite3_errmsg(db));clear();}
};
}
void SqliteHistory::exec(const char* query) const{
    char* error=nullptr;
    if(sqlite3_exec(db_,query,nullptr,nullptr,&error)!=SQLITE_OK){std::string reason=error?error:"SQLite error";sqlite3_free(error);throw std::runtime_error(reason);}
}
SqliteHistory::SqliteHistory(const std::filesystem::path& file){
    std::error_code ec;std::filesystem::create_directories(file.parent_path(),ec);
    if(ec)throw std::runtime_error("Cannot create history directory: "+ec.message());
    auto path=file.string();
#ifndef _WIN32
    // User-local health/process telemetry must not be world-readable.
    ::chmod(file.parent_path().c_str(),S_IRWXU);
#endif
    if(sqlite3_open_v2(path.c_str(),&db_,SQLITE_OPEN_READWRITE|SQLITE_OPEN_CREATE|SQLITE_OPEN_FULLMUTEX,nullptr)!=SQLITE_OK){
        std::string err=db_?sqlite3_errmsg(db_):"Could not open database";sqlite3_close(db_);db_=nullptr;throw std::runtime_error(err);
    }
    try {
#ifndef _WIN32
        ::chmod(path.c_str(),S_IRUSR|S_IWUSR);
#endif
        sqlite3_busy_timeout(db_,2000);
        exec("PRAGMA journal_mode=WAL");exec("PRAGMA synchronous=NORMAL");
        exec("PRAGMA temp_store=MEMORY");exec("PRAGMA wal_autocheckpoint=64");
        int version=0;Statement q(db_,"PRAGMA user_version");if(sqlite3_step(q.stmt)==SQLITE_ROW)version=sqlite3_column_int(q.stmt,0);
        if(version>2)throw std::runtime_error("History was created by a newer SSDHealth release");
        // Repair incomplete v1 databases as well as initializing brand-new stores.
        // All CREATE statements are idempotent, so a partial legacy schema can
        // be brought forward without pretending missing tables already exist.
        if(version<2){
            exec("BEGIN IMMEDIATE");
            try {
                exec("CREATE TABLE IF NOT EXISTS disk_samples(ts_ms INTEGER NOT NULL, drive_id TEXT NOT NULL, write_bps REAL NOT NULL, PRIMARY KEY(ts_ms, drive_id)) WITHOUT ROWID");
                exec("CREATE INDEX IF NOT EXISTS disk_sample_time ON disk_samples(ts_ms)");
                exec("CREATE TABLE IF NOT EXISTS alerts(ts_ms INTEGER NOT NULL, alert_key TEXT NOT NULL, device TEXT NOT NULL, title TEXT NOT NULL, detail TEXT NOT NULL, severity TEXT NOT NULL, PRIMARY KEY(ts_ms, alert_key)) WITHOUT ROWID");
                exec("CREATE TABLE IF NOT EXISTS health_metrics(ts_ms INTEGER NOT NULL, drive_id TEXT NOT NULL, metric TEXT NOT NULL, value TEXT NOT NULL, source TEXT NOT NULL, note TEXT NOT NULL, PRIMARY KEY(ts_ms, drive_id, metric)) WITHOUT ROWID");
                exec("CREATE TABLE IF NOT EXISTS process_samples(ts_ms INTEGER NOT NULL, pid TEXT NOT NULL, start_token TEXT NOT NULL, name TEXT NOT NULL, write_bytes TEXT NOT NULL, write_bps REAL NOT NULL, PRIMARY KEY(ts_ms, pid, start_token)) WITHOUT ROWID");
                exec("PRAGMA user_version=1");exec("COMMIT");
            }catch(...){sqlite3_exec(db_,"ROLLBACK",nullptr,nullptr,nullptr);throw;}
        }
        if(version<2){
            exec("BEGIN IMMEDIATE");
            try {
                exec("CREATE TABLE IF NOT EXISTS disk_hourly(hour_ms INTEGER NOT NULL,drive_id TEXT NOT NULL,sum_write_bps REAL NOT NULL,sample_count INTEGER NOT NULL,PRIMARY KEY(hour_ms,drive_id)) WITHOUT ROWID");
                exec("CREATE TABLE IF NOT EXISTS disk_daily(day_ms INTEGER NOT NULL,drive_id TEXT NOT NULL,sum_write_bps REAL NOT NULL,sample_count INTEGER NOT NULL,PRIMARY KEY(day_ms,drive_id)) WITHOUT ROWID");
                exec("PRAGMA user_version=2");exec("COMMIT");
            }catch(...){sqlite3_exec(db_,"ROLLBACK",nullptr,nullptr,nullptr);throw;}
        }
    }catch(...){sqlite3_close(db_);db_=nullptr;throw;}
}
SqliteHistory::~SqliteHistory(){try{flush();}catch(...){}if(db_)sqlite3_close(db_);}
void SqliteHistory::setRetentionDays(int days) noexcept { retentionDays_=std::clamp(days,1,30); }
void SqliteHistory::append(const HistoryPoint& p){
    if(p.driveId.empty()||p.driveId.size()>512||!std::isfinite(p.writeBytesPerSecond)||p.writeBytesPerSecond<0)return;
    pendingHistory_.push_back(p);
}
void SqliteHistory::appendAlert(const Alert& a){
    if(a.key.empty()||a.key.size()>512)return;
    pendingAlerts_.push_back(a);
}
void SqliteHistory::appendHealth(const PhysicalDrive& d,TimePoint t){
    if(d.id.stable.empty())return;
    auto add=[&](std::string name,const auto& metric){if(metric.value){
        using V=std::decay_t<decltype(*metric.value)>;
        std::string value;
        if constexpr (std::is_same_v<V,std::string>)value=*metric.value;
        else if constexpr (std::is_floating_point_v<V>)value=std::to_string(*metric.value);
        else value=std::to_string(*metric.value);
        pendingHealth_.push_back({millis(t),d.id.stable,std::move(name),std::move(value),metric.source,metric.note});
    }};
    add("temperature_c",d.temperatureC);add("host_bytes_written",d.hostBytesWritten);
    add("host_bytes_written_exact",d.hostWrittenExactBytes);add("host_bytes_read_exact",d.hostReadExactBytes);
    add("host_bytes_read",d.hostBytesRead);add("power_on_hours",d.powerOnHours);
    add("media_errors",d.mediaErrors);add("unsafe_shutdowns",d.unsafeShutdowns);
    add("available_spare_percent",d.availableSparePercent);add("available_spare_threshold_percent",d.availableSpareThresholdPercent);add("percentage_used",d.percentageUsed);
    add("critical_warning",d.criticalWarning);
}
void SqliteHistory::appendProcesses(const std::vector<ProcessIoSnapshot>& ps,TimePoint t,std::size_t count){
    count=std::min(count,ps.size());
    for(std::size_t i=0;i<count;++i){const auto& p=ps[i];
        if(!std::isfinite(p.writeRate)||p.writeRate<0)continue;
        pendingProcess_.push_back({millis(t),p.id,p.name.substr(0,256),p.writeBytes,p.writeRate});
    }
}
void SqliteHistory::flush(){
    if(pendingHistory_.empty()&&pendingAlerts_.empty()&&pendingHealth_.empty()&&pendingProcess_.empty())return;
    exec("BEGIN IMMEDIATE");
    try {
        Statement disk(db_,"INSERT OR REPLACE INTO disk_samples VALUES(?,?,?)");
        for(const auto& p:pendingHistory_){disk.bind(1,millis(p.time));disk.bind(2,p.driveId);disk.bind(3,p.writeBytesPerSecond);disk.done(db_);}
        Statement alert(db_,"INSERT OR REPLACE INTO alerts VALUES(?,?,?,?,?,?)");
        for(const auto& a:pendingAlerts_){alert.bind(1,millis(a.observed));alert.bind(2,a.key);alert.bind(3,a.device);alert.bind(4,a.title);alert.bind(5,a.detail);alert.bind(6,a.severity);alert.done(db_);}
        Statement health(db_,"INSERT OR REPLACE INTO health_metrics VALUES(?,?,?,?,?,?)");
        for(const auto& h:pendingHealth_){health.bind(1,h.ms);health.bind(2,h.drive);health.bind(3,h.metric);health.bind(4,h.value);health.bind(5,h.source);health.bind(6,h.note);health.done(db_);}
        Statement proc(db_,"INSERT OR REPLACE INTO process_samples VALUES(?,?,?,?,?,?)");
        for(const auto& p:pendingProcess_){proc.bind(1,p.ms);proc.bind(2,std::to_string(p.id.pid));proc.bind(3,std::to_string(p.id.startToken));proc.bind(4,p.name);proc.bind(5,std::to_string(p.writeBytes));proc.bind(6,p.writeRate);proc.done(db_);}
        // Keep recent raw samples and collapse older samples into hourly/daily
        // *mean observed rates*. We never sum rates into fictitious bytes.
        const auto hourCut=std::to_string(millis(Clock::now()-std::chrono::hours(1)));
        const auto dayCut=std::to_string(millis(Clock::now()-std::chrono::hours(48)));
        const auto retentionCut=std::to_string(millis(Clock::now()-std::chrono::hours(24*retentionDays_)));
        exec(("INSERT INTO disk_hourly SELECT (ts_ms/3600000)*3600000,drive_id,SUM(write_bps),COUNT(*) "
              "FROM disk_samples WHERE ts_ms < "+hourCut+" GROUP BY (ts_ms/3600000)*3600000,drive_id "
              "ON CONFLICT(hour_ms,drive_id) DO UPDATE SET "
              "sum_write_bps=disk_hourly.sum_write_bps+excluded.sum_write_bps,"
              "sample_count=disk_hourly.sample_count+excluded.sample_count").c_str());
        exec(("DELETE FROM disk_samples WHERE ts_ms < "+hourCut).c_str());
        exec(("INSERT INTO disk_daily SELECT (hour_ms/86400000)*86400000,drive_id,SUM(sum_write_bps),SUM(sample_count) "
              "FROM disk_hourly WHERE hour_ms < "+dayCut+" GROUP BY (hour_ms/86400000)*86400000,drive_id "
              "ON CONFLICT(day_ms,drive_id) DO UPDATE SET "
              "sum_write_bps=disk_daily.sum_write_bps+excluded.sum_write_bps,"
              "sample_count=disk_daily.sample_count+excluded.sample_count").c_str());
        exec(("DELETE FROM disk_hourly WHERE hour_ms < "+dayCut).c_str());
        for(const auto* table:{"disk_samples","alerts","health_metrics","process_samples"}){
            exec(("DELETE FROM "+std::string(table)+" WHERE ts_ms < "+retentionCut).c_str());
        }
        exec(("DELETE FROM disk_hourly WHERE hour_ms < "+retentionCut).c_str());
        exec(("DELETE FROM disk_daily WHERE day_ms < "+retentionCut).c_str());
        // Hard ceilings prevent unexpectedly high polling rates from growing
        // the database indefinitely, even with many simultaneously active disks.
        exec("DELETE FROM disk_samples WHERE (ts_ms,drive_id) NOT IN (SELECT ts_ms,drive_id FROM disk_samples ORDER BY ts_ms DESC LIMIT 4000)");
        exec("DELETE FROM disk_hourly WHERE (hour_ms,drive_id) NOT IN (SELECT hour_ms,drive_id FROM disk_hourly ORDER BY hour_ms DESC LIMIT 6000)");
        exec("DELETE FROM disk_daily WHERE (day_ms,drive_id) NOT IN (SELECT day_ms,drive_id FROM disk_daily ORDER BY day_ms DESC LIMIT 6000)");
        exec("DELETE FROM alerts WHERE (ts_ms,alert_key) NOT IN (SELECT ts_ms,alert_key FROM alerts ORDER BY ts_ms DESC LIMIT 2000)");
        exec("DELETE FROM health_metrics WHERE (ts_ms,drive_id,metric) NOT IN (SELECT ts_ms,drive_id,metric FROM health_metrics ORDER BY ts_ms DESC LIMIT 10000)");
        exec("DELETE FROM process_samples WHERE (ts_ms,pid,start_token) NOT IN (SELECT ts_ms,pid,start_token FROM process_samples ORDER BY ts_ms DESC LIMIT 25000)");
        exec("COMMIT");
        pendingHistory_.clear();pendingAlerts_.clear();pendingHealth_.clear();pendingProcess_.clear();
    }catch(...){sqlite3_exec(db_,"ROLLBACK",nullptr,nullptr,nullptr);throw;}
}
std::vector<HistoryPoint> SqliteHistory::list() const{
    std::vector<HistoryPoint> list;
    Statement raw(db_,"SELECT ts_ms,drive_id,write_bps FROM disk_samples ORDER BY ts_ms DESC LIMIT 4000");
    while(sqlite3_step(raw.stmt)==SQLITE_ROW){
        auto rate=sqlite3_column_double(raw.stmt,2);
        if(std::isfinite(rate)&&rate>=0)list.push_back({TimePoint(std::chrono::milliseconds(sqlite3_column_int64(raw.stmt,0))),textColumn(raw.stmt,1),rate,"raw"});
    }
    for(const auto* query:{"SELECT hour_ms,drive_id,sum_write_bps*1.0/sample_count FROM disk_hourly WHERE sample_count>0 ORDER BY hour_ms DESC LIMIT 6000",
                           "SELECT day_ms,drive_id,sum_write_bps*1.0/sample_count FROM disk_daily WHERE sample_count>0 ORDER BY day_ms DESC LIMIT 6000"}){
        Statement stmt(db_,query);
        const std::string resolution=std::string(query).find("hour_ms")!=std::string::npos?"hourly":"daily";
        while(sqlite3_step(stmt.stmt)==SQLITE_ROW){
            auto rate=sqlite3_column_double(stmt.stmt,2);
            if(std::isfinite(rate)&&rate>=0)list.push_back({TimePoint(std::chrono::milliseconds(sqlite3_column_int64(stmt.stmt,0))),textColumn(stmt.stmt,1),rate,resolution});
        }
    }
    list.insert(list.end(),pendingHistory_.begin(),pendingHistory_.end());
    std::sort(list.begin(),list.end(),[](const auto& a,const auto& b){return a.time<b.time;});
    return list;
}
std::vector<Alert> SqliteHistory::recentAlerts(std::size_t count) const{
    std::vector<Alert> out;
    Statement q(db_,"SELECT ts_ms,alert_key,device,title,detail,severity FROM alerts ORDER BY ts_ms DESC LIMIT ?");
    sqlite3_bind_int64(q.stmt,1,static_cast<sqlite3_int64>(std::min<std::size_t>(count,2000)));
    while(sqlite3_step(q.stmt)==SQLITE_ROW){out.push_back({textColumn(q.stmt,1),textColumn(q.stmt,2),textColumn(q.stmt,3),textColumn(q.stmt,4),textColumn(q.stmt,5),TimePoint(std::chrono::milliseconds(sqlite3_column_int64(q.stmt,0)))});}
    out.insert(out.end(),pendingAlerts_.begin(),pendingAlerts_.end());
    std::sort(out.begin(),out.end(),[](const auto& a,const auto& b){return a.observed<b.observed;});
    if(out.size()>count)out.erase(out.begin(),out.end()-count);
    return out;
}
std::string SqliteHistory::schemaVersion() const {Statement q(db_,"PRAGMA user_version");return sqlite3_step(q.stmt)==SQLITE_ROW?std::to_string(sqlite3_column_int(q.stmt,0)):"unknown";}
}
