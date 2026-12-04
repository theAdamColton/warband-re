#ifndef WBRE_APPLICATION_H
#define WBRE_APPLICATION_H

class Application
{
  public:
    double m_fElapsedTime; // 0x00
    ~Application() {}
    void FrameMove();
    void FinalCleanup();
    void OneTimeSceneInit();
    void load_language_csv_files();
    void load_game_variables();
    void load_skyboxes();
};

#endif
