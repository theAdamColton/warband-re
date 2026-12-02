#ifndef WBRE_APPLICATION_H
#define WBRE_APPLICATION_H

class Application
{
  public:
    ~Application() {}
    void FinalCleanup();
    void OneTimeSceneInit();
};

#endif
