#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>

/* ProcessorInformation (11), PROCESSOR_POWER_INFORMATION layout. */
typedef struct {
    ULONG number, max_mhz, current_mhz, limit_mhz, max_idle, current_idle;
} Power;
typedef LONG (WINAPI *ReadPower)(int,void *,ULONG,void *,ULONG);
typedef struct {
    unsigned polls, valid, low, high, max, limit;
    unsigned long long sum;
    LONG error;
    unsigned perf_count;
    double perf_sum,perf_low,perf_high;
} Window;
static Window samples;
static CRITICAL_SECTION guard;

void cpu_init(void) { InitializeCriticalSection(&guard); }

/* Some systems always report the nominal MHz. Also collect Windows'
   frequency-relative performance counter, which can exceed 100% on boost.
   Use the English path API even on localized Windows installations. */
typedef struct { DWORD status; double value; } PerfValue;
static double processor_performance(void) {
    typedef LONG (WINAPI *Open)(LPCSTR,ULONG_PTR,HANDLE *);
    typedef LONG (WINAPI *Add)(HANDLE,LPCSTR,ULONG_PTR,HANDLE *);
    typedef LONG (WINAPI *Collect)(HANDLE);
    typedef LONG (WINAPI *Read)(HANDLE,DWORD,DWORD *,PerfValue *);
    static HANDLE query,counter;
    static Collect collect;
    static Read read_value;
    static int tried;
    static DWORD last_poll;
    DWORD now=GetTickCount();
    if(!tried) {
        tried=1;
        HMODULE lib=LoadLibraryExA("pdh.dll",NULL,0x800);
        if(!lib) return -1;
        Open open_query=(Open)GetProcAddress(lib,"PdhOpenQueryA");
        Add add=(Add)GetProcAddress(lib,"PdhAddEnglishCounterA");
        collect=(Collect)GetProcAddress(lib,"PdhCollectQueryData");
        read_value=(Read)GetProcAddress(lib,"PdhGetFormattedCounterValue");
        if(!open_query || !add || !collect || !read_value ||
           open_query(NULL,0,&query) ||
           add(query,"\\Processor Information(_Total)\\% Processor Performance",0,&counter)) {
            counter=NULL;
            return -1;
        }
    } else if(now-last_poll<900) return -1;
    last_poll=now;
    PerfValue v={0};
    if(!counter || collect(query) || read_value(counter,0x8200,NULL,&v) || v.status>1) return -1;
    return v.value;
}

/* Called by the existing map worker, never from the render loop. */
void cpu_sample(void) {
    static ReadPower read_power;
    static Power *data;
    static DWORD count;
    static int initialized;
    if(!initialized) {
        SYSTEM_INFO info;
        GetSystemInfo(&info);
        count=info.dwNumberOfProcessors;
        HMODULE lib=LoadLibraryExA("powrprof.dll",NULL,0x800 /* SYSTEM32 */);
        if(lib) read_power=(ReadPower)GetProcAddress(lib,"CallNtPowerInformation");
        if(count && count<=4096) data=HeapAlloc(GetProcessHeap(),0,count*sizeof *data);
        initialized=1;
    }
    double perf=processor_performance();
    LONG status=(read_power && data)?read_power(11,NULL,0,data,count*sizeof *data):-1;
    EnterCriticalSection(&guard);
    if(perf>=0) {
        if(!samples.perf_count || perf<samples.perf_low) samples.perf_low=perf;
        if(perf>samples.perf_high) samples.perf_high=perf;
        samples.perf_sum+=perf;
        ++samples.perf_count;
    }
    if(status) samples.error=status;
    else {
        ++samples.polls;
        for(DWORD i=0;i<count;++i) {
            unsigned mhz=data[i].current_mhz;
            if(!mhz) continue;
            if(!samples.valid || mhz<samples.low) samples.low=mhz;
            if(mhz>samples.high) samples.high=mhz;
            if(data[i].max_mhz>samples.max) samples.max=data[i].max_mhz;
            if(!samples.valid || data[i].limit_mhz<samples.limit) samples.limit=data[i].limit_mhz;
            samples.sum+=mhz;
            ++samples.valid;
        }
    }
    LeaveCriticalSection(&guard);
}

static ULONGLONG file_ticks(FILETIME t) {
    return ((ULONGLONG)t.dwHighDateTime<<32)|t.dwLowDateTime;
}

/* Reset on entry/resume, so menu time never enters gameplay windows. */
void cpu_window(FILE *log) {
    static ULONGLONG previous;
    static DWORD last;
    static BOOL have_previous;
    FILETIME created,ended,kernel,user;
    BOOL ok=GetThreadTimes(GetCurrentThread(),&created,&ended,&kernel,&user);
    ULONGLONG now=ok?file_ticks(kernel)+file_ticks(user):0;
    DWORD wall=GetTickCount();
    EnterCriticalSection(&guard);
    Window w=samples;
    samples=(Window){0};
    LeaveCriticalSection(&guard);
    if(log) {
        fprintf(log,"\n  cpu: polls=%u",w.polls);
        if(w.valid)
            fprintf(log," windows_mhz_min=%u avg=%.0f max=%u rated_max=%u lowest_limit=%u",
                    w.low,(double)w.sum/w.valid,w.high,w.max,w.limit);
        else fprintf(log," windows_mhz=unavailable");
        if(w.error) fprintf(log," power_status=%08lx",(unsigned long)w.error);
        if(w.perf_count)
            fprintf(log," performance_pct_min=%.1f avg=%.1f max=%.1f",w.perf_low,
                    w.perf_sum/w.perf_count,w.perf_high);
        else fprintf(log," performance_pct=unavailable");
        if(ok && have_previous && wall!=last)
            fprintf(log," game_thread_cpu_pct=%.1f",(double)(now-previous)/(100.0*(wall-last)));
    }
    previous=now;
    last=wall;
    have_previous=ok;
}
