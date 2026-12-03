// rglGame_object: a game object with virtual construction/destruction hooks.

#ifndef WBRE_RGL_GAME_OBJECT_H
#define WBRE_RGL_GAME_OBJECT_H

class rglGame_object
{
  public:
    virtual ~rglGame_object() {}
    virtual void _rgl_construct_obj() {}
    virtual void destruct_obj() {}
};

class rglSimple_game_object
{
  public:
    virtual ~rglSimple_game_object() {}
    virtual void _rgl_construct_obj() {}
    virtual void destruct_obj() {}
};

#endif
