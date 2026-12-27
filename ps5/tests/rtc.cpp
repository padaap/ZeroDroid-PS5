#include <cassert>
#include <iostream>
#include <string>
extern "C" {
#include <peer.h>
}

int main() {
    assert(peer_init()==0);
    PeerConfiguration config{};
    config.audio_codec=CODEC_OPUS;
    config.video_codec=CODEC_H264;
    config.datachannel=DATA_CHANNEL_STRING;
    PeerConnection* peer=peer_connection_create(&config);
    assert(peer);
    const char* data=peer_connection_create_offer(peer);
    assert(data);
    std::string offer=data;
    for (auto field : {"H264/90000", "opus/48000/2", "a=recvonly", "webrtc-datachannel",
                       "a=fingerprint:sha-256 ", "a=ice-ufrag:"}) {
        if(offer.find(field)==std::string::npos) {
            std::cerr<<"SDP incompleta, campo ausente "<<field<<"\n";
            return 1;
        }
    }
    peer_connection_close(peer);
    peer_connection_destroy(peer);
    peer_deinit();
    std::cout<<"OK  Oferta WebRTC local com H.264, Opus e canal de dados\n";
}
