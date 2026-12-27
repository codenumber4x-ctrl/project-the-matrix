#include "FEBioLib/febio.h"
#include "FECore/FECoreKernel.h"
#include "FECore/FECoreFactory.h"
#include "FECore/FEModel.h"
#include "FEBioLib/FEBioModel.h"
#include "FECore/FEParamValidator.h"
#include "FECore/FEProperty.h"
#include <cstdio>
#include <unistd.h>
#include <sys/wait.h>
#include <string>
static std::string esc(const char* s){std::string o;if(s)for(;*s;++s){if(*s=='"'||*s=='\\')o+='\\';if((unsigned char)*s>=32)o+=*s;}return o;}
int main(){
  febio::InitLibrary(); auto& k=FECoreKernel::GetInstance(); k.ShowDeprecationWarnings(false);
  FILE* f=fopen("febio.jsonl","w");
  for(int i=0;i<k.Modules();++i){fprintf(f,"{\"module\":\"%s\",\"desc\":\"%s\",\"status\":%d,\"id\":%d}\n",esc(k.GetModuleName(i)).c_str(),esc(k.GetModuleDescription(i)).c_str(),k.GetModuleStatus(i),k.FindModuleID(k.GetModuleName(i)));}
  fflush(f);
  for(int i=0;i<k.FactoryClasses();++i){auto* c=k.GetFactoryClass(i); if(!c)continue;
    fprintf(f,"{\"i\":%d,\"name\":\"%s\",\"cls\":\"%s\",\"base\":\"%s\",\"sup\":\"%s\",\"mod\":\"%s\",\"spec\":%d}\n",i,esc(c->GetTypeStr()).c_str(),esc(c->GetClassName()).c_str(),esc(c->GetBaseClassName()).c_str(),esc(FECoreKernel::SuperClassString(c->GetSuperClassID())).c_str(),c->GetModuleID()?esc(k.GetModuleNameFromId(c->GetModuleID())).c_str():"core",c->GetSpecID());
    fflush(f);
    pid_t p=fork(); if(p==0){ alarm(20);
      auto* mod=c->GetModuleID()?k.GetModuleNameFromId(c->GetModuleID()):"solid";
      FEBioModel fem; fem.SetActiveModule(mod);
      FECoreBase* o=c->CreateInstance(&fem); if(!o)_exit(3);
      std::string s="{\"pi\":"+std::to_string(i)+",\"params\":[";
      auto& L=o->GetParameterList(); auto it=L.first(); char b[256];
      for(int j=0;j<L.Parameters();++j,++it){FEParam& q=*it; std::string def;
        if(q.type()==FE_PARAM_DOUBLE&&q.dim()==1){snprintf(b,256,"%g",q.value<double>());def=b;}
        else if(q.type()==FE_PARAM_INT&&q.dim()==1){def=std::to_string(q.value<int>());}
        else if(q.type()==FE_PARAM_BOOL&&q.dim()==1)def=q.value<bool>()?"true":"false";
        std::string r; if(auto*v=dynamic_cast<FEDoubleValidator*>(q.GetValidator())){auto g=v->GetRange();snprintf(b,256,"%d %g %g",(int)g.m_rt,g.m_fmin,g.m_fmax);r=b;}
        else if(auto*v=dynamic_cast<FEParamDoubleValidator*>(q.GetValidator())){auto g=v->GetRange();snprintf(b,256,"%d %g %g",(int)g.m_rt,g.m_fmin,g.m_fmax);r=b;}
        s+=std::string(j?",":"")+"{\"n\":\""+esc(q.name())+"\",\"t\":"+std::to_string((int)q.type())+",\"u\":\""+esc(q.units())+"\",\"hu\":"+(q.units()?"1":"0")+",\"d\":\""+def+"\",\"r\":\""+r+"\",\"l\":\""+esc(q.longName())+"\"}";}
      s+="],\"props\":[";
      for(int j=0;j<o->PropertyClasses();++j){auto*q=o->PropertyClass(j);s+=std::string(j?",":"")+"{\"n\":\""+esc(q->GetName())+"\",\"c\":\""+esc(q->GetClassName())+"\",\"req\":"+(q->IsRequired()?"1":"0")+"}";}
      s+="]}\n"; fputs(s.c_str(),f); fflush(f); _exit(0);}
    int st; waitpid(p,&st,0); if(!(WIFEXITED(st)&&WEXITSTATUS(st)==0)){fseek(f,0,SEEK_END);fprintf(f,"{\"fail\":%d,\"st\":%d}\n",i,st);fflush(f);} else fseek(f,0,SEEK_END);
  } fclose(f); return 0;}
