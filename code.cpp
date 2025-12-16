#include <iostream>
#include <string>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <unistd.h>
#include <cstring>
#include <thread>
#include <atomic>

using namespace std;

atomic<bool> running(true);
int semid;
char* sharedMem;
string lastMsg = "";
string userName;

void waitSem() {
    struct sembuf s = {0, -1, 0};
    semop(semid, &s, 1);
}

void signalSem() {
    struct sembuf s = {0, 1, 0};
    semop(semid, &s, 1);
}

void readLoop() {
    while (running) {
        waitSem();
        string msg = sharedMem;
        signalSem();

        size_t sep = msg.find('|');
        if (sep != string::npos) {
            string sender = msg.substr(0, sep);
            string text = msg.substr(sep + 1);

            if (sender != userName && text != lastMsg) {
                cout << "\n------------------------\n";
                cout << sender << ": " << text << endl;
                cout << "------------------------\n";
                lastMsg = text;
                cout << userName << " > ";
                cout.flush();
            }
        }
        usleep(100000);
    }
}

int main() {
    system("clear");
    cout << "=== TERMINAL CHAT ===\nType 'exit' to quit\n\n";

    cout << "Enter your name: ";
    getline(cin, userName);

    key_t keyMem = 1234;
    int shmId = shmget(keyMem, 1024, 0666 | IPC_CREAT);
    sharedMem = (char*) shmat(shmId, nullptr, 0);

    key_t keySem = 5678;
    semid = semget(keySem, 1, 0666 | IPC_CREAT);
    semctl(semid, 0, SETVAL, 1);

    thread reader(readLoop);

    string myMsg;
    while (true) {
        cout << userName << " > ";
        getline(cin, myMsg);

        waitSem();
        strcpy(sharedMem, (userName + "|" + myMsg).c_str());
        signalSem();

        if (myMsg == "exit") break;
    }

    running = false;
    reader.join();
    shmdt(sharedMem);

    return 0;
}
