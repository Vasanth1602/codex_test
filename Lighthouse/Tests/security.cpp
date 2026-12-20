#include "Checkpoint.h"
#include "Cove.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sys/stat.h>

namespace fs = std::filesystem;
using namespace cove;

void require(bool result, const char* message) {
    if (!result) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

int main() {
    World world;
    Game game(world);
    game.startHarbour();
    const auto saved=game.checkpoint();
    require(saved.size()==saveLength,"Update save framing when changing versions");
    for (size_t i=0;i<saved.size();++i) {
        require(!game.restore(saved.substr(0,i)),"Accepted truncated save");
        for (char byte : {'\0','\n','/',':','9',char(255)}) {
            auto bad=saved;
            bad[i]=byte;
            require(!game.restore(bad) && game.checkpoint()==saved,"Invalid field changed progress");
        }
    }

    char directory[]="build/checkpoints-XXXXXX";
    require(mkdtemp(directory)!=nullptr,"Create test directory");
    const fs::path root=fs::absolute(directory), slot=root/"game.sav", original=root/"other";
    require(loadCheckpoint(slot,game)==LoadResult::Missing,"Missing slot");
    require(!storeCheckpoint("relative.sav",game),"Relative save");
    require(storeCheckpoint(slot,game),"New checkpoint");
    struct stat info{};
    require(stat(slot.c_str(),&info)==0 && !(info.st_mode&0077),"Private permissions");
    Game next(world);
    require(loadCheckpoint(slot,next)==LoadResult::Loaded && next.checkpoint()==saved,"Round trip");
    game.voyage.line=1;
    require(storeCheckpoint(slot,game) && loadCheckpoint(slot,next)==LoadResult::Loaded &&
            next.voyage.line,"Atomic replacement");
    std::ofstream(slot,std::ios::binary)<<"COVE2 111111131\r\n";
    require(loadCheckpoint(slot,next)==LoadResult::Loaded && next.docked(),"Legacy Windows checkpoint");
    const auto clean=next.checkpoint();
    for (const auto& bad : {saved+"\n\n",saved+"\r",saved+std::string(1,'\0'),saved+"\nextra",
                            std::string(1024*1024,'0'),std::string{}}) {
        std::ofstream(slot,std::ios::binary)<<bad;
        require(loadCheckpoint(slot,next)==LoadResult::Unavailable && next.checkpoint()==clean,
                "Unexpected save framing");
    }
    fs::remove(slot);
    std::ofstream(original)<<saved;
    auto blocked=[&] {
        require(loadCheckpoint(slot,next)==LoadResult::Unavailable && !storeCheckpoint(slot,next),
                "Unsafe file accepted");
        fs::remove(slot);
    };
    fs::create_symlink(original,slot);
    blocked();
    fs::create_hard_link(original,slot);
    blocked();
    require(mkfifo(slot.c_str(),0600)==0,"Create special file fixture");
    blocked();
    fs::create_directory(slot);
    blocked();
    require(fs::file_size(original)==saved.size(),"Changed unrelated file");
    fs::remove(original);
    require(fs::is_empty(root),"Left temporary checkpoint");
    fs::remove(root);

    for (auto name : soundFiles) {
        std::ifstream file(std::string("Content/Field/")+name+".wav",std::ios::binary);
        std::vector<unsigned char> wav(std::istreambuf_iterator<char>(file),{});
        require(validSound(wav.data(),wav.size()),"Rejected original audio");
        require(!validSound(wav.data(),43) && !validSound(wav.data(),wav.size()-2),"Truncated audio");
        for (int i=0;i<44;++i) {
            wav[i]^=1;
            require(!validSound(wav.data(),wav.size()),"Malformed audio");
            wav[i]^=1;
        }
    }
    std::cout<<"Checkpoint validation, safe file handling and PCM tests passed.\n";
}
