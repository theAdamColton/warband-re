#ifndef WBRE_APPLICATION_H
#define WBRE_APPLICATION_H

class Application
{
  public:
    ~Application() {}
    void FinalCleanup();
    void OneTimeSceneInit();
    void load_language_csv_files();
};

#endif
