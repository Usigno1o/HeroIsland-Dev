// Standalone interface experiment only. No network, DB, loaded game DLL or live actor.
#include <windows.h>
#include <cstdio>
#include <cassert>
#include <cstdint>
#include <limits>
#include <type_traits>
#include "IConnectSink.h"
#include "IThingFactory.h"
#include "DBStruct.h"
#include "DCreatureProp.h"

static int g_nStep;
static const void* CheckRequiredFields(const char* buf, int nLen){
    g_nStep=0;
#include "build/guard.inc"
    return buf;
}

// Deliberately fail closed for operations needing a real world or storage.
struct LocalProbe final : IConnectSink {
    unsigned discarded=0, saveRequests=0, unexpected=0;
    bool stopped=false;
    void OnRecv(LPCSTR,int) override {++unexpected;}
    void OnCloseConnect() override {stopped=true;}
    DWORD GetSocketID() override {return INVALID_SOCKET;}
    CONN_STATE GetConnectSinkState() override {return stopped?enConnState_Logout:enConnState_Login;}
    IActor* GetActor() override {return nullptr;}
    BOOL StartConnectSink(DWORD,DWORD) override {return FALSE;}
    BOOL Clean() override {stopped=true;return TRUE;}
    BOOL IsHaveUsed() override {return FALSE;}
    BOOL KickUser(DWORD,SC_ERRORCODE_MSGFORMAT&) override {return Clean();}
    BOOL SendData(LPCSTR bytes,int len) override {
        if(stopped||!bytes||len<=0)return FALSE;
        ++discarded;return TRUE;
    }
    void OnMessage(DWORD msg,LPCSTR,int) override {
        if(stopped)return;
        if(msg==enConnSink_Save)++saveRequests;
        else if(msg==enConnSink_UserLogout)stopped=true;
        else ++unexpected;
    }
    BOOL CloseConnect(CLOSE_CONN) override {return Clean();}
    BOOL GetClientInfo(char*,WORD&) override {return FALSE;}
    void OnRet(long,int,int,int,char*,int,char*,int) override {++unexpected;}
    void RegGetUserData(DWORD,BOOL,BOOL) override {++unexpected;}
    void SetCanOpt(BOOL) override {}
    char* GetActorFlags(int) override {return nullptr;}
};
// Arithmetic experiment only: never derive AI decisions from the client display.
static bool healAt30(int32_t hp,int32_t maxHp){
    return hp>0 && maxHp>0 && int64_t(hp)*100<=int64_t(maxHp)*30;
}
int main(){
    assert(healAt30(300,1000) && !healAt30(301,1000));
    assert(healAt30(600000000,2000000000) && !healAt30(600000001,2000000000));
    assert(!healAt30(0,1000) && !healAt30(100,0));
    using LoginHP=decltype(SActorLogin_Get::lCurHP);
    using SyncAttack=decltype(SACTORPROP_SNYC::nClose_A);
    printf("Header field max only: login HP %lld, sync attack %lld. Ratio boundary PASS.\n",
        (long long)(std::numeric_limits<LoginHP>::max)(),(long long)(std::numeric_limits<SyncAttack>::max)());
    static_assert(sizeof(void*)==4 && !std::is_abstract<LocalProbe>::value,"need x86 and complete interface");
    LocalProbe session;
    SBuild_Actor args;
    SActorLogin_Get role{};
    SGoodsGet_Get equip{},bag12{},bag34{};
    args.pData=&role;args.pEquip_Packet=&equip;args.pArray_Bags1_2=&bag12;args.pArray_Bags3_4=&bag34;
    auto check=[&](){return CheckRequiredFields((const char*)&args,sizeof args);};
    assert(!check() && g_nStep==10002);
    args.pConnectSink=&session;
    assert(check() && !g_nStep);
    assert(!CheckRequiredFields((const char*)&args,0) && g_nStep==10001);
    args.pArray_Bags3_4=nullptr;
    assert(!check() && g_nStep==10002);
    auto link=args.pConnectSink;
    assert(link->SendData("x",1));
    link->OnMessage(enConnSink_Save,nullptr,0);
    link->OnMessage(enConnSink_UserLogout,nullptr,0);
    assert(!link->SendData("x",1) && link->Clean());
    assert(session.discarded==1 && session.saveRequests==1 && session.unexpected==0);
    printf("PASS x86 IConnectSink, factory input guards, local notifications. No actor instantiated.\n");
    printf("Bytes: build=%zu HP(load/save)=%zu/%zu level=%zu attack(internal/sync)=%zu/%zu\n",
        sizeof(args),sizeof(role.lCurHP),sizeof(SActorUpdate_Set::lCurHP),sizeof(role.lExploitLevel),
        sizeof(SACTOR_PROP_PRIVATE::nClose_A),sizeof(SACTORPROP_SNYC::nClose_A));
}
