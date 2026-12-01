#include "json.hpp"
#include "health.hpp"
#include "monitor.hpp"
#include "tool.hpp"
#include "diagnostics.hpp"
#include "process_tree.hpp"
#include "process_activity.hpp"
#include "sqlite_history.hpp"
#include "nvme_log.hpp"
#include "quiet_hours.hpp"
#ifdef __linux__
#include "topology.hpp"
#endif
#include <iostream>
#include <fstream>
#include <filesystem>
#include <cmath>
#include <chrono>
#include <thread>
#include <stdexcept>
#include <array>
#include <sqlite3.h>
namespace fs=std::filesystem;
int passed=0,failed=0;
#define CHECK(test) do { if(!(test)){std::cerr<<"FAIL "<<__FILE__<<":"<<__LINE__<<" "<<#test<<'\n';++failed;}else ++passed; }while(false)
#include "process_activity_checks.hpp"
#include "desktop_checks.hpp"
#include "group_io_checks.hpp"
#include "trace_checks.hpp"
#include "tool_checks.hpp"
std::string fixture(const std::string& file){
    for(const auto& path: {fs::path("tests/fixtures")/file,fs::path("../../tests/fixtures")/file,fs::path("../../../tests/fixtures")/file}){
        std::ifstream f(path);if(f){return std::string(std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>());}
    }
    throw std::runtime_error("fixture not found: "+file);
}
int main(){
    using namespace ssd;
    checkProcessActivity();
    checkDesktopPolicies();
    checkGroupIo();
    checkTracing();
    checkToolExecution();
    {
        auto report=collectDiagnostics();
        CHECK(!report.platform.empty());
        CHECK(!report.architecture.empty());
        CHECK(!report.capabilities.empty());
        auto serialized=diagnosticsJson(report);
        auto parsed=json::parse(serialized);
        CHECK(parsed.has_value());
        if(parsed){CHECK(parsed->at("platform").str()==report.platform);CHECK(parsed->at("capabilities").kind==json::Value::Array);}
        CHECK(serialized.find("/home/")==std::string::npos);
        CHECK(diagnosticsText(report).find("not proof")!=std::string::npos);
    }
    {
        std::string err;
        auto valid=json::parse(R"({"text":"a\\n😀","a":[1,2,3],"c":true,"max":18446744073709551615})",&err);
        CHECK(valid.has_value());
        if(valid){CHECK(valid->at("a").at(2).u64()==3);CHECK(valid->at("max").u64()==18446744073709551615ULL);}
        CHECK(!json::parse("{\"x\": 2,}").has_value());
        CHECK(!json::parse("[1,2]garbage").has_value());
        CHECK(!json::parse("{\"x\": \"\\uDEAD\"}").has_value());
        CHECK(!json::parse("["+std::string(68,'[')+"1"+std::string(68,']')+"]").has_value());
        CHECK(!json::parse("1000000000000000000000000000")->u64().has_value());
    }
    {
        QuietHours hours{true,22*60,8*60};
        CHECK(isQuietNow(hours,22*60));
        CHECK(isQuietNow(hours,23*60+59));
        CHECK(isQuietNow(hours,0));
        CHECK(isQuietNow(hours,7*60+59));
        CHECK(!isQuietNow(hours,8*60));
        CHECK(!isQuietNow(hours,12*60));
        CHECK(!isQuietNow({false,22*60,8*60},23*60));
        CHECK(!isQuietNow({true,60,60},60));
        CHECK(!isQuietNow({true,-1,60},20));
        CHECK(!isQuietNow(hours,1440));
        CHECK(isQuietNow({true,9*60,17*60},9*60));
        CHECK(!isQuietNow({true,9*60,17*60},17*60));
    }
    {
        auto doc=json::parse(fixture("nvme.json"));CHECK(bool(doc));
        PhysicalDrive d;d.model="original";
        if(doc){auto parsed=parseSmartctl(d,*doc,Clock::now());CHECK(parsed.hasUsefulData);}
        CHECK(d.model=="Fixture NVMe SSD");
        CHECK(d.percentageUsed.value==7);
        CHECK(d.availableSparePercent.value==98);
        CHECK(d.hostBytesWritten.value==512000000000ULL);
        CHECK(d.hostBytesRead.value==63209472000ULL);
        CHECK(d.powerOnHours.value==6000);
        CHECK(d.temperatureC.value && *d.temperatureC.value==38);
        CHECK(d.manufacturerState=="PASSED");
        CHECK(maskSerial(d.serial)=="••••0123");
        // smartctl's exact JSON string sibling is used when NVMe 128-bit
        // counters cannot be represented by uint64_t.
        auto large=ssd::json::parse(R"({"nvme_smart_health_information_log":{"data_units_written":{"string":"340282366920938463463374607431768211455"},"available_spare_threshold":10}})");
        PhysicalDrive huge;
        if(large){auto r=parseSmartctl(huge,*large,Clock::now());CHECK(r.hasUsefulData);}
        CHECK(!huge.hostBytesWritten.value);
        CHECK(huge.hostWrittenExactBytes.value=="174224571863520493293247799005065324264960000");
        CHECK(!safeMultiply(~U64{0},2));
        CHECK(!smoothRate(std::nullopt,-1));
        CHECK(!smoothRate(std::nullopt,100,0));
        CHECK(smoothRate(std::nullopt,100)==100.0);
        CHECK(smoothRate(100.0,200.0,0.25)==125.0);
        CHECK(!counterRate(std::nullopt,10,1));
        CHECK(!counterRate(20,10,1));
        CHECK(!counterRate(5,7,0));
        CHECK(counterRate(5,15,2)==5.0);
        CHECK(!counterRate(5,15,301)); // suspend or unexpectedly long sampling gap
    }
    {
        auto json=json::parse(fixture("sata.json"));CHECK(bool(json));PhysicalDrive d;
        if(json)parseSmartctl(d,*json,Clock::now());
        CHECK(d.temperatureC.value && *d.temperatureC.value==33);
        CHECK(d.powerOnHours.value==2890);
        CHECK(!d.hostBytesWritten.value); // SATA vendor attribute units cannot be universally interpreted
        auto disabled=json::parse(fixture("smart_disabled.json"));CHECK(bool(disabled));
        PhysicalDrive disabledDrive;
        if(disabled)CHECK(!parseSmartctl(disabledDrive,*disabled,Clock::now()).hasUsefulData);
        CHECK(disabledDrive.smartCapability.state==CapabilityStatus::TemporarilyUnavailable);
        CHECK(!disabledDrive.temperatureC.value);
        auto unsupported=json::parse(R"({"smart_support":{"available":false}})");
        PhysicalDrive unsupportedDrive;
        if(unsupported)CHECK(!parseSmartctl(unsupportedDrive,*unsupported,Clock::now()).hasUsefulData);
        CHECK(unsupportedDrive.smartCapability.state==CapabilityStatus::Unsupported);
        auto usb=json::parse(fixture("usb_no_smart.json"));CHECK(bool(usb));
        PhysicalDrive usbDrive;
        if(usb)CHECK(!parseSmartctl(usbDrive,*usb,Clock::now()).hasUsefulData);
        CHECK(usbDrive.smartCapability.state!=CapabilityStatus::Supported);
        auto apple=json::parse(fixture("apple_partial.json"));CHECK(bool(apple));
        PhysicalDrive appleDrive;
        if(apple)CHECK(parseSmartctl(appleDrive,*apple,Clock::now()).hasUsefulData);
        CHECK(appleDrive.temperatureC.value==39);
        CHECK(!appleDrive.hostBytesWritten.value);
        auto emptyNvme=json::parse(R"({"nvme_smart_health_information_log":{}})");
        PhysicalDrive emptyDrive;
        if(emptyNvme)CHECK(!parseSmartctl(emptyDrive,*emptyNvme,Clock::now()).hasUsefulData);
        CHECK(emptyDrive.smartCapability.state!=CapabilityStatus::Supported);
        auto zeroTemp=json::parse(R"({"temperature":{"current":0}})");
        PhysicalDrive zeroDrive;
        if(zeroTemp)CHECK(!parseSmartctl(zeroDrive,*zeroTemp,Clock::now()).hasUsefulData);
        CHECK(!zeroDrive.temperatureC.available());
        auto denied=ssd::json::parse(fixture("smart_denied.json"));CHECK(bool(denied));
        PhysicalDrive forbidden;if(denied){CHECK(!parseSmartctl(forbidden,*denied,Clock::now()).hasUsefulData);
            CHECK(forbidden.smartCapability.state==CapabilityStatus::PermissionDenied);}
    }
    {
        ThresholdAlerts engine;PhysicalDrive d;d.id.stable="nvme0";d.model="Test";
        d.manufacturerState="FAILED";d.temperatureC.value=77.0;d.mediaErrors.value=3;
        auto now=Clock::now();auto first=engine.evaluate({d},now);CHECK(first.size()==3);
        CHECK(engine.evaluate({d},now+std::chrono::seconds(10)).empty());
        CHECK(engine.evaluate({d},now+std::chrono::minutes(31)).size()==3);
        CHECK(engine.evaluate({},now).empty());
        ThresholdAlerts configured;
        configured.configure({85,5,1});
        PhysicalDrive changed;changed.id.stable="custom";changed.temperatureC.value=80;
        changed.availableSparePercent.value=8;changed.diskWriteRate.value=2*1024*1024.0;
        auto custom=configured.evaluate({changed},now);CHECK(custom.size()==1);
        CHECK(custom[0].key=="custom/write-rate");
        ThresholdAlerts restored;restored.restore(custom);
        restored.configure({85,5,1});
        CHECK(restored.evaluate({changed},now+std::chrono::seconds(10)).empty());
    }
    {
        std::vector<ProcessIoSnapshot> ps(3);
        ps[0].id={10,100};ps[0].parentPid=0;ps[0].writeBytes=100;ps[0].writeRate=1;
        ps[1].id={11,101};ps[1].parentPid=10;ps[1].writeBytes=200;ps[1].writeRate=2;
        ps[2].id={12,102};ps[2].parentPid=11;ps[2].writeBytes=300;ps[2].writeRate=3;
        aggregateProcessTree(ps);
        CHECK(ps[0].treeWriteBytes==600);CHECK(ps[0].treeWriteRate==6.0);
        CHECK(ps[0].treeProcessCount==3);CHECK(ps[1].treeWriteBytes==500);
        ps[0].id.startToken=999;aggregateProcessTree(ps);
        CHECK(ps[0].treeWriteBytes==100); // reused ancestor PID cannot own older children
    }
    {
        auto path=fs::temp_directory_path()/("ssdhealth-tests-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))/"history.tsv";
        auto when=Clock::now();
        {BoundedHistory store(path);store.append({when,"disk0",1024.0});store.flush();CHECK(fs::exists(path));}
        {BoundedHistory store(path);auto h=store.list();CHECK(h.size()==1);if(h.size()==1){CHECK(h[0].driveId=="disk0");CHECK(std::abs(h[0].writeBytesPerSecond-1024)<0.01);}}
        fs::remove_all(path.parent_path());
    }
    {
        CHECK(multiplyDecimal("18446744073709551615",512000)=="9444732965739290426880000");
        CHECK(!multiplyDecimal("12B",512000));
        CHECK(multiplyDecimal("00000",512000)=="0");
        std::array<std::uint8_t,512> log{};
        log[0]=2;log[1]=55;log[2]=1;log[3]=98;log[4]=10;log[5]=7;
        // Data Units Written = 1,000,000; read 123,456; power-on hours 6,000.
        auto le=[&](int base,U64 number){for(int j=0;j<8;++j){log[base+j]=std::uint8_t(number&255);number>>=8;}};
        le(48,1000000);le(32,123456);le(128,6000);le(144,17);le(160,2);
        PhysicalDrive d;auto now=Clock::now();
        CHECK(!parseNvmeSmartLog(d,log.data(),50,now,"fixture"));
        CHECK(!d.availableSparePercent.available());
        CHECK(parseNvmeSmartLog(d,log.data(),log.size(),now,"fixture"));
        CHECK(d.availableSparePercent.value==98);
        CHECK(d.availableSpareThresholdPercent.value==10);
        CHECK(d.percentageUsed.value==7);
        CHECK(d.temperatureC.value==38);
        CHECK(d.hostBytesWritten.value==512000000000ULL);
        CHECK(d.hostBytesRead.value==63209472000ULL);
        CHECK(d.powerOnHours.value==6000);
        CHECK(d.unsafeShutdowns.value==17);
        CHECK(d.mediaErrors.value==2);
        CHECK(d.criticalWarning.value==2);
        CHECK(d.smartCapability.state==CapabilityStatus::Supported);
        for(int j=48;j<64;++j)log[j]=0xff;
        CHECK(unsigned128Decimal(log.data()+48)=="340282366920938463463374607431768211455");
        auto big=multiplyDecimal(unsigned128Decimal(log.data()+48),512000);
        CHECK(big=="174224571863520493293247799005065324264960000"); // replaced below with exact constant
        PhysicalDrive overflow;CHECK(parseNvmeSmartLog(overflow,log.data(),log.size(),now,"fixture"));
        CHECK(!overflow.hostBytesWritten.available());
        CHECK(overflow.hostWrittenExactBytes.value==big);
    }
    {
        const auto directory=fs::temp_directory_path()/("ssdhealth-sqlite-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        auto file=directory/"history.sqlite3";
        auto now=Clock::now();
        {SqliteHistory db(file);
            CHECK(db.schemaVersion()=="2");
            for(int i=0;i<4010;++i)db.append({now-std::chrono::milliseconds(5000-i),"nvme-fixture",double(i)});
            PhysicalDrive d;d.id.stable="nvme-fixture";d.percentageUsed={5,"fixture",now,"device-reported"};
            db.appendHealth(d,now);
            Alert a{"smart/nvme-fixture","NVMe","Critical warning","test","critical",now};db.appendAlert(a);
            ProcessIoSnapshot p;p.id={444,999};p.name="disk-writer";p.writeBytes=12345;p.writeRate=55;
            db.appendProcesses({p},now);
            db.flush();CHECK(db.list().size()==4000);
            CHECK(db.recentAlerts().size()==1);
        }
        {SqliteHistory reopened(file);
            CHECK(reopened.schemaVersion()=="2");
            CHECK(reopened.list().size()==4000);
            CHECK(reopened.recentAlerts().size()==1);
            auto a=reopened.recentAlerts();CHECK(a[0].key=="smart/nvme-fixture");
        }
        sqlite3* sql=nullptr;CHECK(sqlite3_open_v2(file.string().c_str(),&sql,SQLITE_OPEN_READONLY,nullptr)==SQLITE_OK);
        if(sql){sqlite3_stmt* stmt=nullptr;
            CHECK(sqlite3_prepare_v2(sql,"SELECT count(*) FROM health_metrics",-1,&stmt,nullptr)==SQLITE_OK);
            if(stmt){CHECK(sqlite3_step(stmt)==SQLITE_ROW);CHECK(sqlite3_column_int(stmt,0)==1);sqlite3_finalize(stmt);}
            sqlite3_close(sql);
        }
        fs::remove_all(directory);
    }
    {
        const auto directory=fs::temp_directory_path()/("ssdhealth-rollups-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        const auto dbfile=directory/"history.sqlite3";
        const auto now=Clock::now();
        {SqliteHistory db(dbfile);
            db.append({now-std::chrono::hours(3),"disk-rollup",100});
            db.append({now-std::chrono::hours(3)+std::chrono::milliseconds(50),"disk-rollup",300});
            db.append({now-std::chrono::hours(72),"disk-rollup",1000});
            db.append({now,"disk-rollup",20});db.flush();
            auto h=db.list();CHECK(h.size()==3);
            bool hourly=false,daily=false,raw=false;
            for(const auto& p:h){
                if(p.resolution=="hourly"){hourly=true;CHECK(p.writeBytesPerSecond==200);}
                if(p.resolution=="daily"){daily=true;CHECK(p.writeBytesPerSecond==1000);}
                if(p.resolution=="raw"){raw=true;CHECK(p.writeBytesPerSecond==20);}
            }
            CHECK(hourly);CHECK(daily);CHECK(raw);
            // Repeated flush must not double-count moved aggregate rows.
            db.append({now+std::chrono::milliseconds(100),"disk-rollup",22});db.flush();
            h=db.list();CHECK(h.size()==4);
        }
        {SqliteHistory reopened(dbfile);CHECK(reopened.list().size()==4);}
#ifndef _WIN32
        auto perms=fs::status(dbfile).permissions();
        CHECK((perms&fs::perms::others_read)==fs::perms::none);
        CHECK((perms&fs::perms::group_read)==fs::perms::none);
#endif
        fs::remove_all(directory);
    }
    {
        const auto directory=fs::temp_directory_path()/("ssdhealth-retention-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        auto file=directory/"history.sqlite3";
        const auto now=Clock::now();
        {SqliteHistory db(file);
            db.setRetentionDays(0);
            CHECK(db.retentionDays()==1);
            db.setRetentionDays(31);
            CHECK(db.retentionDays()==30);
            db.setRetentionDays(1);
            db.append({now-std::chrono::hours(75),"expired",300});
            db.append({now-std::chrono::hours(2),"recent",200});
            db.flush();
            const auto points=db.list();
            CHECK(points.size()==1);
            if(points.size()==1)CHECK(points[0].driveId=="recent");
        }
        fs::remove_all(directory);
    }
    {
        // Upgrade a legacy version-1 database to the version-2 rollup schema.
        auto folder=fs::temp_directory_path()/("ssdhealth-upgrade-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        fs::create_directories(folder);
        auto path=folder/"history.sqlite3";sqlite3* db=nullptr;
        CHECK(sqlite3_open(path.string().c_str(),&db)==SQLITE_OK);
        if(db){
            CHECK(sqlite3_exec(db,"PRAGMA user_version=1; CREATE TABLE disk_samples(ts_ms INTEGER,drive_id TEXT,write_bps REAL);",
                    nullptr,nullptr,nullptr)==SQLITE_OK);
            sqlite3_close(db);
        }
        {SqliteHistory upgraded(path);
            CHECK(upgraded.schemaVersion()=="2");
            auto current=Clock::now();
            upgraded.append({current,"legacy-disk",12});
            upgraded.appendAlert({"legacy-warning","legacy-disk","Test warning","detail","warning",current});
            PhysicalDrive d;d.id.stable="legacy-disk";d.powerOnHours={55,"fixture",current,""};
            upgraded.appendHealth(d,current);
            upgraded.flush();
            CHECK(upgraded.list().size()==1);
            CHECK(upgraded.recentAlerts().size()==1);
        }
        {SqliteHistory reopened(path);
            CHECK(reopened.list().size()==1);
            CHECK(reopened.recentAlerts().size()==1);
        }
        fs::remove_all(folder);
    }
#ifdef __linux__
    {
        using namespace ssd::linux_topology;
        CHECK(classifyTransport("nvme0n1","/sys/devices/pci0000") == "NVMe");
        CHECK(classifyTransport("sdb","/sys/devices/pci/usb3/3-1/host7") == "USB bridge");
        CHECK(classifyTransport("sda","/sys/devices/pci/ata1/host0") == "SATA");
        CHECK(classifyTransport("sda","/sys/devices/pci/virtio0/host0") == "Virtual");
        CHECK(classifyTransport("sda","/sys/devices/pci/host0") == "SCSI (transport unknown)");
        CHECK(classifyTransport("dm-0","") == "Virtual/mapped");
        auto ms=parseMountInfo("77 1 253:0 / /some\\040where rw - ext4 /dev/mapper/vg-data rw\n"
                               "78 1 259:1 / /boot rw - vfat /dev/nvme0n1p1 rw\n");
        CHECK(ms.size()==2);
        CHECK(ms[0].mount=="/some where");
        CHECK(ms[0].majorMinor=="253:0");
        const auto root=fs::temp_directory_path()/("ssdhealth-topology-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        fs::create_directories(root/"nvme0n1"/"nvme0n1p1");
        std::ofstream(root/"nvme0n1"/"nvme0n1p1"/"partition")<<"1";
        fs::create_directory_symlink(root/"nvme0n1"/"nvme0n1p1",root/"nvme0n1p1");
        fs::create_directories(root/"dm-0"/"slaves");
        fs::create_directory_symlink(root/"nvme0n1p1",root/"dm-0"/"slaves"/"nvme0n1p1");
        CHECK(hasPhysicalAncestor(root,"nvme0n1p1","nvme0n1"));
        CHECK(hasPhysicalAncestor(root,"dm-0","nvme0n1"));
        CHECK(!hasPhysicalAncestor(root,"dm-0","sda"));
        auto nodes=dependentNodes(root,"nvme0n1");
        CHECK(std::find(nodes.begin(),nodes.end(),"nvme0n1p1")!=nodes.end());
        CHECK(std::find(nodes.begin(),nodes.end(),"dm-0")!=nodes.end());
        fs::remove_all(root);
    }
#endif
    {
        auto backend=makePlatformBackend();CHECK(bool(backend));
        unsigned denied=0;auto processes=backend->processes(denied);
        std::cout<<"Live processes readable="<<processes.size()<<" denied="<<denied<<"\n";
        // Running in CI containers and sandboxes may not expose any block disks.
        auto drives=backend->enumerate();std::cout<<"Live disks found="<<drives.size()<<"\n";
        CHECK(!backend->platformDiagnostics().empty());
    }
    std::cout<<"SSDHealth core tests: "<<passed<<" passed, "<<failed<<" failed\n";
    return failed==0?0:1;
}
