#include <iostream>
#include <iomanip>
#include <SDL/SDL_net.h>
#include <vector>
#include <unistd.h>
#include <pthread.h>

using namespace std;

class WebService // {{{
{ public:
    WebService(Uint16 port);
    virtual ~WebService();

    void Lock() { pthread_mutex_lock(&myLock); }
    void Unlock() { pthread_mutex_unlock(&myLock); }
    void Start();
    void Stop();
    bool Live() { return myLive; }

    void AddMessage(const string& msg);
    const vector<string> &Messages();
    
    IPaddress &Port() { return myPort; }
    
  private:
    std::vector<std::string> myMessages;
    pthread_t myThread;
    IPaddress myPort;
    pthread_mutex_t myLock;
    bool myLive;
}; // }}}

WebService::WebService(Uint16 port) // {{{
: myLive(false)
{ pthread_mutex_init(&myLock,NULL);
  if(SDLNet_ResolveHost(&myPort,NULL,port)==-1)
  { cerr << "WebService::WebService: Unable to resolve host port " << SDLNet_GetError() << endl;
    return;
  }
  Start();
} // }}}

WebService::~WebService() // {{{
{ Stop();
} // }}}

vector<string> ModtagBeskedder(TCPsocket &forbindelse) // {{{
{ vector<string> beskedder;
  char data[4096];
  int len=SDLNet_TCP_Recv(forbindelse,data,4096);
  if (len>0)
  { //cout << "ModtagBeskedder: Modtog besked af længde: " << len << endl;
    string datastr=string(data,len);
    while (datastr.length()>0)
    { size_t besked_deler=datastr.find('\n');
      if (besked_deler!=string::npos)
      { beskedder.push_back(datastr.substr(0,besked_deler));
        datastr=datastr.substr(besked_deler+1);
        //cout << "Server: Tilføjede besked fra data" << endl;
      }
      else 
      { cerr << "ModtagBeskedder: Intet linjeskift i besked" << endl;
        break;
      }   
    }   
  }     
  else  
  {     
    cerr << "ModtagBeskedder: Modtog ingen beskedder" << endl;
  }     
  return beskedder;
} // }}}

void *webservice_thread(void *arg) // {{{
{ WebService *service=(WebService*)arg;
  TCPsocket server_forbindelse=SDLNet_TCP_Open(&service->Port());
  // Take requests as long as service is not stopped
  while (service->Live())
  { TCPsocket forbindelse=SDLNet_TCP_Accept(server_forbindelse);
    // Check for connection
    if (!forbindelse)
      usleep(100000);
    else
    { // Receive request
      char req_data[4096];
      int len=SDLNet_TCP_Recv(forbindelse,req_data,4096);
      if (len>0)
      { string req(req_data,len);
        //cout << "webservice_thread: Received request " << req << endl;
        // Check type of request
        if (req.substr(0,9)=="GET /quit")
        { cout << "Received quit request" << endl;
          SDLNet_TCP_Send(forbindelse,"OK",2);
          service->Stop();
        }
        else if (req.substr(0,10)=="GET /send/")
        { cout << "Received send request" << endl;
          string poststr=req.substr(10);
          size_t pos=poststr.find("/");
          if (pos!=string::npos)
            poststr=poststr.substr(0,pos);
          service->AddMessage(poststr);
          SDLNet_TCP_Send(forbindelse,"OK",2);
          cout << "Added Message: " << poststr << endl;
        }
        else if (req.substr(0,13)=="GET /messages")
        { cout << "Received messages request" << endl;
          string resp="Messages:\n";
          service->Lock();
          for (size_t i=0; i<service->Messages().size(); ++i)
          { resp+=service->Messages()[i]+"\n";
          }
          service->Unlock();
          SDLNet_TCP_Send(forbindelse,resp.c_str(),resp.size()-1);
        }
      }
    }
    SDLNet_TCP_Close(forbindelse);
  }
  return NULL;
} // }}}

void WebService::Start() // {{{
{ Lock();
  if (!myLive)
  { myLive=true;
    pthread_create(&myThread, NULL, webservice_thread, (void*)this);
  }
  Unlock();
} // }}}

void WebService::Stop() // {{{
{ Lock();
  myLive=false;
  Unlock();
} // }}}

void WebService::AddMessage(const string &msg) // {{{
{ Lock();
  myMessages.push_back(msg);
  Unlock();
} // }}}

const vector<string> &WebService::Messages() // {{{
{ return myMessages;
} // }}}

//class WebClient
//{ public:
//    WebClient(std::string host, Uint16 port);
//    virtual ~WebClient();
//    
//    void Send(std::string);
//    std::vector<std::string> Receive();
//
//  private:
//    time_t mySyncTime;
//};
//
//void chat(const string &navn)
//{ string besked;
//  while (besked!="quit")
//  { getline(cin,besked);
//    cout << navn << ": " << besked << endl;
//  }
//}
//
//void client(const char *server, const char *port)
//{
//}

int main(int argc, char **argv) {
  if(SDLNet_Init()==-1) 
  { 
    printf("SDLNet_Init: %s\n",SDLNet_GetError()); 
    SDL_Quit(); 
    return -1; 
  }

  WebService service(8888);
  while (service.Live())
  { //cout << "Waiting for service to finish..." << endl;
    usleep(100000);
  }
  cout << "Service quit!" << endl;
  //if (argc==3 && string("-s")==argv[1]) // Run as server
  //  server(argv[2]);
  //else if (argc==4 && string("-c")==argv[1]) //Run as client
  //  client(argv[2],argv[3]);
  return 0;
}
