#include "UiPreferences.h"
#include <filesystem>
#include <fstream>
#include <unistd.h>
static void uiPreferencesChecks() {
    char temporary[]="/tmp/jc303-ui-test-XXXXXX";
    const char* created=mkdtemp(temporary);require(created,"preference temporary directory");
    const std::string directory=created;
    const auto file=std::filesystem::path(directory)/"ui-preferences.txt";
    auto wait=[](const auto& prefs,int expected){
        for(int i=0;i<200 && prefs->status()==1;++i)std::this_thread::sleep_for(std::chrono::milliseconds(5));
        require(prefs->status()==expected,"preference worker save status");
    };
    {
        auto a=UiPreferences::shared(directory.c_str()),b=UiPreferences::shared(directory.c_str());
        require(a==b&&a->banner(),"default ON and shared across instances");
        require(!std::filesystem::exists(file),"opening must not create preference files");
        a->banner(false);wait(a,0);require(!b->banner(),"global preference follows other instance");
    }
    {
        auto p=UiPreferences::shared(directory.c_str());require(!p->banner(),"OFF survives all instances closing");
        for(int i=0;i<101;++i)p->banner(i%2==0);
        p->banner(false); // destructor must flush latest even without waiting
    }
    {
        auto p=UiPreferences::shared(directory.c_str());require(!p->banner(),"rapid changes flush latest");
        p->banner(true);wait(p,0);
    }
    {
        auto p=UiPreferences::shared(directory.c_str());require(p->banner(),"ON also persists");
    }
    {std::ofstream stream(file);stream<<"corrupt preference";}
    {auto p=UiPreferences::shared(directory.c_str());require(p->banner(),"corrupt file falls back ON");}
    std::filesystem::remove(file);
    const auto unrelated=std::filesystem::path(directory)/"unrelated.txt";
    {std::ofstream stream(unrelated);stream<<"unchanged";}
    std::filesystem::create_symlink(unrelated,file);
    {
        auto p=UiPreferences::shared(directory.c_str());require(p->banner(),"symlink never read");
        p->banner(false);wait(p,2);
        std::ifstream stream(unrelated);std::string value;stream>>value;require(value=="unchanged","symlink target must not change");
    }
    std::filesystem::remove_all(directory);
    // Real engine: sound/program/project restoration must never overwrite UI choice.
    Plugin a(false),b(false);
    const bool original=a.fx->get(a.fx,index("presetInfoBanner"))>.5f;
    const auto state=chunk(a);
    a.set("presetInfoBanner",0);
    a.fx->dispatch(a.fx,2,0,1,nullptr,0);loadChunk(a,state);
    require(b.fx->get(b.fx,index("presetInfoBanner"))==0,"preset/project restore retains device-wide OFF");
    require(chunk(a)==state,"UI preference must not alter sound chunk");
    require(a.fx->dispatch(a.fx,26,index("presetInfoBanner"),0,nullptr,0)==0,"device setting must not be automatable");
    a.set("presetInfoBanner",original?1:0);
    std::puts("UI preferences: default/shared/persisted/latest/corrupt/symlink and sound-state isolation PASS");
}
