#if !defined(SAIL_GAME_LAYER_H)
#include "D:/ExternalCustomAPIs/Types/typedefs.h"
#include "D:/ExternalCustomAPIs/Game/code/game_framework_dll_include.h"
#include "D:/ExternalCustomAPIs/MemoryPools/code/memory_pool_dll_include.h"
#include "D:/ExternalCustomAPIs/OBJLoader/code/obj_parser_dll_include.h"
#include "scripting.h"
#include "sail_data_collection.h"
#include "ocean.h"
#include "terrain.h"

#if defined(_MSC_VER)
#define GAME_CALL __vectorcall
#elif defined(__clang__) || defined(__GNUC__)
#define GAME_CALL __attribute__((vectorcall))
#else
#define GAME_CALL
#endif

#define MAXLINECOUNT 16
#define BOATFROMWATER -1.4f
#define HEALTHBARCOUNT 6
#define HEALTHBARCOUNT2 HEALTHBARCOUNT * 2

enum player_state
{
    epm_boat,
    epm_fp,
};

struct uv_offset_result
{
    v2 lowUV;
    v2 highUV;
};

enum e_weather_level : u8
{
    ewl_1 = 2,
    ewl_2 = 4,
    ewl_3 = 6,
    ewl_4 = 8,
};

enum icon_type
{
    eit_health,
    eit_boat_health,
    eit_boat,
    eit_food,
};

enum static_cam_location
{ 
    scl_center,
    scl_left,
    scl_right
};

struct ui_element
{
    texture* uiTexture;
    ui_update* uiInfo;
    bool32 beenShown;
    bool32 tutorial;
    v2 ndcPos;
    bool32 usesAtlas;
};

#define MAX_ATLAS_ELEMENTS 64

struct atlas_info
{
    i32 refWidth;
    i32 refHeight;

    i32 width;
    i32 height;

    i32 columns;
    i32 rows;

    v2I charRange;
    v2I numRange;

    v2I asciiCharRange;
    v2I asciiNumRange;

    ui_update elementInfo[MAX_ATLAS_ELEMENTS];
    i32 numOfAtlasElements;
    i32 elementIndex;
};

struct ui_cursor
{
    v2 pos;
    ui_element* cursorElement;
};

struct ui_lines
{
    v2 a;
    v2 b;
    v2 worldPos;
};

enum ui_mode
{
    eum_map,
    eum_health,
    eum_off,
};

enum icon_mapping
{
    eim_health,
    eim_boatHealth,
    eim_food,
    eim_boat,
};


#define UIMODECOUNT 2
#define NUMOFMAPPAWNS 7
#define ICONELEMENTCOUNT 3
#define ATLASCOUNT 1

struct hud
{
    atlas_info textAtlas;
    atlas_info iconAtlas;
    ui_element iconAtlasElement;
    
    
    union
    {
	ui_element uiElements[18];
	struct
	{
	    ui_element rightBumper;
	    ui_element leftBumper;

	    ui_element leftStick;
	    ui_element rightStick;

	    ui_element map;
	    ui_element mapPlayer;
	    ui_element mapCursor;
	    
	    ui_element boatDir;
	    ui_element windDir;
	    ui_element compass;
	    ui_element courseDir;
	    
	    ui_element maxSpeed;
	    ui_element wordAtlas;

	    ui_element speedText;

	    ui_element timeText;

	    ui_element windTimeHeader;
	    ui_element windTime_01;	
	    ui_element windTime_02;	
	    ui_element windTime_03;
	    
	    ui_element boatHealth;

	    ui_element playerHealthIcon;
	    ui_element boatHealthIcon;
	    ui_element playerFoodIcon;

	    ui_element terminator;
	};
    };

    //pawns includes the map itself
    i32 numOfMapPawns;
    ui_element* mapPawns[NUMOFMAPPAWNS];
    bool32 menuVisible;
    ui_cursor cursor;

    ui_lines lines[MAXLINECOUNT];
    ui_lines healthBarLines[HEALTHBARCOUNT];
    i32 numOfDrawnLines;
    i32 prevNumOfDrawnLines;
    i32 currentLine;
    bool32 linesInitialized;

    ui_mode mode;
    i16 uiModeIndex;

    atlas_info* allAtlases[ATLASCOUNT];
    i32 atlasIndex;
};


enum play_mode
{
    epm_play,
    epm_ui,
};

struct time
{
    i32 hour;
    i32 minutes;
    r32 seconds;
};

struct world_clock
{
    time gameCurrentTime;
    r32 dayLengthMinutes; //in minutes
    r32 dayLengthSeconds;
    r32 elapsedTimeSeconds;
    r32 elapsedTimeMinutes;
};

struct fp_player
{
    health playerHealth;
    health playerFood;

    v2 movementChange;

    v4 forward;
    v4 stickForward;
    r32 movementSpeed;
    
    v4 velocity;
    v4 acceleration;
    v4 position;

    transform playerTransform;
};

struct game_state
{
    tutorial_data tutorialData;
    r32 msPerFrame;
    u8 weatherLevel;
    u8 newWeatherLevel;
    spawned_obj_info* skybox;
    hud* gameHUD;
    static_cam_location currentCamLocation;
    play_mode playMode;
    player_state playerState;
    world_clock worldClock;

    fp_player* player;

    game_ocean* gameOcean;
    health* allHealthBars[HEALTHBARCOUNT];//make sure you assign these

    terrain* terrainInfo;
};

enum sail_orientation
{
    so_closeHauled = 0,
    so_closeReach = 22,
    so_beamReach = 45,
    so_broadReach = 67,
    so_running = 90,
};

enum tack_orientation
{
    to_starboard,
    to_port
};

struct angle_comparison
{
    r32 currentAngle;
    r32 previousAngle;
};

struct sail_type
{
    tack_orientation tackOrientation;
    sail_orientation sailOrientation;

    v4 qSailRot;
    v4 qTargetRot;
    v4 sailForward;
    v4 startRot;

    v4 locationOffset;

    v4 rotOffset;
    
    r32 pitch;
    r32 yaw;
    r32 roll;

    r32 targetYaw;

    r32 localYaw;
    r32 localPitch;

    v3 targetSailRotations;
    
    angle_comparison sailToBoat;
};

typedef struct updates
{
    union
    {
	struct
	{
	    v3 eTargetRotations;
	    v3 eCurrentRotations;
	    v3 eStartRotations;
	    bool32 inRotation;
	    bool32 resetStartRotation;	    
	};
	struct
	{
	    v3 vTargetLocations;
	    v3 vCurrentLocations;
	    v3 vStartLocations;
	    bool32 inMovement;
	    bool32 resetStartLocation;
	};
    };


    r32 currentLerp;
    r32 lerpSpeed;

    v4 vCurrent;
    v4 qCurrent;


} rotational_update, location_update;


struct timer
{
    r32 time;
    bool32 running;
    r32 endTime;
};

struct variance
{
    v3 eMajorRotations;
    v3 eMinorRotations;
    r32 varianceAmount;
    r32 diffMaxMin;
    bool32 varianceInit;
};

struct wind_change
{
    i32 hour;
    i32 minute;

    r32 newWindDirection;
};

struct sailing
{
    v4 windDirection;
    rotational_update windRotation; //put this in when finished refactoring
    r32 windSpeed;
    sail_type mainSail;
    bool32 windInRotation;

    v3 eMajorRotation;
    v3 eMinorRotation;
    bool32 varianceInit;
    
    timer windVarTimer;

    variance windVariance;

    wind_change windChanges[3];
};

enum boat_cam_mode
{
    bcm_steer,
    bcm_winch
};

struct wind_sock
{
    spawned_obj_info* model;
    v4 startRot;
    v4 currRot;
    v4 targetRot;
};

struct lerp_update
{
    r32 value;
    r32 lerpP; //lerp percent
    bool32 lerpRunning;
};

struct real_update
{
    r32 target;
    r32 start;

    lerp_update updateInfo;
};

struct wave_component
{
    r32 amplitude;
    r32 waveLength;
    r32 angleDegrees;
    r32 speed;
};

struct wave_properties
{

    u32 waveCount;
    wave_component components[8];
    r32 averageWaveDir;
};

struct wave
{
    r32 t;
    r32 waveSpeed;
    v2 currentPoint;
    v2 tangentPoint;
    v2 normalPoint;
    wave_properties properties;
    wave_properties waveMinMaxProperties;

};

struct winch
{
    spawned_obj_info* winchModel;
    
    v4 targetRot;
    v4 currRot;
    v4 startRot;
};

struct speedometer
{
    spawned_obj_info* movingMesh;

    r32 localRollStart;
    r32 currRoll;
    r32 maxRoll;
    r32 minRoll;
};

enum boat_movement_direction
{
    bmd_forward,
    bmd_waves,
};

struct boat_entity
{
    boat_movement_direction movementDirection;
    
    boat_cam_mode boatCameraMode;
//Quaternions
    v4 qTargetRot;
    v4 currRot;
    v4 startRot;


    //Vectors
    v4 forward;
    v4 up;
    v4 right;
    
    wind_sock windSock;

    r32 windAngle;
    r32 sailAngle;

    r32 boatToSail;
    
    r32 pitch;
    r32 yaw;
    r32 roll;

    v3 targetBoatRotations;
    v4 angularVelocity;

    r32 yPosVel;

    r32 currTargetYaw;
    r32 varianceTargetYaw;

    v4 destLocation; 
    
    r32 currRotTime;
    r32 lerpTimeSpeed;

    spawned_obj_info* objInfo;
    spawned_obj_info* mast;
    spawned_obj_info* windModelBottom;
    spawned_obj_info* windModelTop;
    spawned_obj_info* windCardinal;


    spawned_obj_info* speedometerBottom;
    speedometer speedOmeter;
    winch winchL;
    winch winchR;
    
    i32 flag;

    bool32 isRotating;
    static_cam_location staticCamLocation;

    v4 centerCamOffset;
    v4 leftCamOffset;
    v4 rightCamOffset;
    v4 currCamOffset;

    r32 topSpeed;
    r32 bottomSpeed;
    r32 movementSpeed;

    sailing sailInfo;

    wave waveInfo;

    i32 output;
    r32 rOutput;
    v4 vOutput;

    variance rotationVariance;
    timer boatRotationTimer;

    rotational_update rotationUpdate;

    v4 oceanGridLocation;
    location_update oceanGridUpdate;
    r32 normalizedSpeed;

    r32 tiltAffect;

    v4 velocity;

    health healthComponent;
    
    health sailHealth;
    health sheetHealth;
    health hullHealth;

    r32 timeSpentWinching;
};

struct joystick_rotation
{
    v2 stickAverage;

    r32 angle;
    bool32 clockwise; //true==clockwise false==counterclockwise
    i32 quad;
};

struct sail_initialize_data
{
    game_loaded_objs gameObjs;

    game_loaded_textures gameTextures;
    boat_entity boat;
    bool32 isFreeCam;

    joystick_rotation newJoystick;
    joystick_rotation oldJoystick;

    spawned_obj_info* skybox;
    spawned_obj_info* theSun;
    game_ocean gameOcean;

    fp_player player;
    health* allHealthBars[HEALTHBARCOUNT];

    terrain allTerrain;
};

struct platform_info
{
    v2 aspect;
    framework_arenas frameworkArenas; //Assign in win32 layer
    parse_obj_data_code* parseObjCode; //assign this as well

    
};

struct inherited_location_info
{
    v4 inheritedRotation;
    v4 targetForward;
    v4 position;
};


inline v4 
GetForwardVector(r32 pitch, r32 yaw)
{
    v4 result =
    {
	(r32)(cosf(pitch) * sin(yaw)),
	(r32)(sinf(pitch)),
	(r32)(cosf(yaw) * cosf(pitch))
    };

    result = NormalizeV3(result);
    return(result);
}

inline r32
MapValue(v2 oRange, v2 nRange, r32 value)
{
    r32 result = (nRange.x + value) * ((nRange.y - nRange.x) / (oRange.y - oRange.x));
    return(result);
}

inline i32
MapValue(v2I oRange, v2I nRange, i32 value)
{
    r32 t = ((r32)value - (r32)oRange.x) / ((r32)oRange.y - (r32)oRange.x);
    i32 result = (i32)roundf((r32)nRange.x + t * ((r32)nRange.y - (r32)nRange.x));
    return(result);
}

inline v2
Map(v2 oRange, v2 nRange, v2 v)
{
    v2 result = {};
    result.x = MapValue(oRange, nRange, v.x);
    result.y = MapValue(oRange, nRange, v.y);
    return(result);

}

#define SAIL_UPDATE(name) void GAME_CALL name(game_framework_dll_code* gameFrameworkCode, memory_pool_dll_code* memoryPoolCode, game_input* input, game_camera* camera, r32 gameDeltaTime, sail_initialize_data* initData, game_state* gameState)
typedef SAIL_UPDATE(sail_update);

//replace sail_initialize_data w/ game_camera, put sail_initialize_data as pointer and make it a magic function
//otherwise we have to worry about everything in this sail_intialize_data struct to be alignas(16) and that's too
//much work
#define SAIL_INITIALIZE(name) game_camera GAME_CALL name(sail_initialize_data* initData, game_framework_dll_code* gameFrameworkCode, memory_pool_dll_code* memoryPoolCode, platform_info* platformInfo, program_memory* pgMem, hud* gameHUD)
typedef SAIL_INITIALIZE(sail_initialize);

#define SAIL_GAME_LAYER_H
#endif
