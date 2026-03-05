#include <iostream>
#include <iomanip>
#include <SDL/SDL_net.h>
#include <vector>
#include <unistd.h>
#include <pthread.h>

using namespace std;

struct Besked
{ string fra;
  string til;
  string besked;
  string tid;
};

int main(int argc, char **argv) {
  if(SDLNet_Init()==-1) 
  { 
    printf("SDLNet_Init: %s\n",SDLNet_GetError()); 
    SDL_Quit(); 
    return -1; 
  }


  vector<string> messages;
  Uint16 port=8888;
  IPaddress ipPort;
  if(SDLNet_ResolveHost(&ipPort,NULL,port)==-1)
  { printf("SDLNet_ResolveHost: %s\n",SDLNet_GetError()); 
    SDL_Quit(); 
    return -1; 
  }

  TCPsocket server_forbindelse=SDLNet_TCP_Open(&ipPort);
  // Take requests as long as service is not stopped
  for (;;)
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
          break;
        }
        else if (req.substr(0,10)=="GET /send/")
        { cout << "Received send request" << endl;
          string poststr=req.substr(10);
          size_t pos=poststr.find("/");
          if (pos!=string::npos)
            poststr=poststr.substr(0,pos);
          messages.push_back(poststr);
          SDLNet_TCP_Send(forbindelse,"OK",2);
          cout << "Added Message: " << poststr << endl;
        }
        else if (req.substr(0,13)=="GET /messages")
        { cout << "Received messages request" << endl;
          string resp="Messages:\n";
          for (size_t i=0; i<messages.size(); ++i)
          { resp+=messages[i]+"\n";
          }
          SDLNet_TCP_Send(forbindelse,resp.c_str(),resp.size()-1);
        }
      }
    }
    SDLNet_TCP_Close(forbindelse);
  }

  cout << "Service quit!" << endl;
  //if (argc==3 && string("-s")==argv[1]) // Run as server
  //  server(argv[2]);
  //else if (argc==4 && string("-c")==argv[1]) //Run as client
  //  client(argv[2],argv[3]);
  return 0;
}
