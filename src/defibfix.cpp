// SPDX-License-Identifier: GPL-3.0-only
#include "extension.h"
#include <iplayerinfo.h>
#include "CDetour/detours.h"

#define GAMEDATA_FILE "defibfix"
#define HX_LOG 1

CDetour *hg_getPlayer = NULL;
CDetour *hg_defibStart = NULL;
CDetour *hg_defibEnd = NULL;
CDetour *hg_deadPlayer = NULL;

#if defined __WIN32__ || defined _WIN32 || defined WIN32
typedef void *(__thiscall *tCBaseEntity__SetAbsOrigin)(CBaseEntity *, Vector const *);
#else
typedef void (*tCBaseEntity__SetAbsOrigin)(CBaseEntity *, const Vector *);
#endif

tCBaseEntity__SetAbsOrigin CBaseEntity__SetAbsOrigin;

IGameConfig *hg_conf = NULL;
IServerGameEnts *gameents = NULL;

DefibFix g_DefibFix;
SMEXT_LINK(&g_DefibFix);

/**
 *	return -1           // Мёртвый игрок не найден.
 *	return (от 1 до 32) // Номер кандидата в воскрешение.
 **/
int DefibFix::GetCandidate(void)
{
	int iPriority1 = -1;
	int iPriority2 = -1;
	int iPriority3 = -1;
	int iTeam = 0;
	int i = 1;

	bool bAlive;

#if HX_LOG
	g_pSM->LogMessage(myself, "GetCandidate()");
#endif

	while (i <= 32)
	{
		IGamePlayer *player = playerhelpers->GetGamePlayer(i);

		if (player && player->IsInGame())
		{
			IPlayerInfo *info = player->GetPlayerInfo();

			if (info && info->IsConnected())
			{
				iTeam = info->GetTeamIndex(); // 1 - Spectators, 2 - Survivors, 3 - Infected
				bAlive = !info->IsDead();

				if (info->IsFakeClient())
				{
					if (iTeam == 2)
					{
						if (!bAlive)
						{
							iPriority3 = i;

#if HX_LOG
							g_pSM->LogMessage(myself, "GetCandidate: candidate %d [%s] -> priority3 (fake, team=%d, alive=%d)", i, info->GetName(), iTeam, bAlive);
#endif
						}
					}
				}
				else
				{
					if (iTeam == 2)
					{
						if (!bAlive)
						{
							if (iIgnored != i)
							{
								iPriority1 = i;

#if HX_LOG
								g_pSM->LogMessage(myself, "GetCandidate: candidate %d [%s] -> priority1 (real, team=%d, alive=%d, ignored=%d)", i, info->GetName(), iTeam, bAlive, iIgnored);
#endif
							}
							else
							{
								iPriority2 = i;

#if HX_LOG
								g_pSM->LogMessage(myself, "GetCandidate: candidate %d [%s] -> priority2 (real, team=%d, alive=%d, ignored=%d)", i, info->GetName(), iTeam, bAlive, iIgnored);
#endif
							}
						}
					}
					else
					{
						if (iTeam == 1)
						{
							iPriority2 = i;

#if HX_LOG
							g_pSM->LogMessage(myself, "GetCandidate: candidate %d [%s] -> priority2 (real, team=1 spectator)", i, info->GetName());
#endif
						}
					}
				}
			}
		}

		i += 1;
	}

	if (iPriority1 > 0)
	{
#if HX_LOG
		g_pSM->LogMessage(myself, "Выбран %d", iPriority1);
#endif
		return iPriority1;
	}

	if (iPriority2 > 0)
	{
#if HX_LOG
		g_pSM->LogMessage(myself, "Выбран %d", iPriority2);
#endif
		return iPriority2;
	}

#if HX_LOG
	g_pSM->LogMessage(myself, "Выбран %d", iPriority3);
#endif

	return iPriority3;
}

DETOUR_DECL_STATIC1(HxPlayerSpawn, void *, int, character)
{
	if (g_DefibFix.iDefib)
	{
		g_DefibFix.iDefib = 0;
		int iDead = g_DefibFix.GetCandidate();

		if (iDead > 0)
		{
			g_DefibFix.iIgnored = iDead;
#if HX_LOG
			g_pSM->LogMessage(myself, "HxPlayerSpawn %d, (character %d)", iDead, character);
#endif
			return gamehelpers->ReferenceToEntity(iDead);
		}

#if HX_LOG
		g_pSM->LogMessage(myself, "Ошибка");
#endif
		return 0;
	}

	return DETOUR_STATIC_CALL(HxPlayerSpawn)(character);
}

DETOUR_DECL_MEMBER4(HxDefibStart, void, int, reserved, void *, player, void *, entity, float, reserved2)
{
#if HX_LOG
	g_pSM->LogMessage(myself, "HxDefibStart: reserved=%d player=%p entity=%p reserved2=%f", reserved, player, entity, reserved2);
#endif

	if (!entity)
	{
#if HX_LOG
		g_pSM->LogMessage(myself, "HxDefibStart entity=0 return");
#endif
		return;
	}

	edict_t *edict = gameents->BaseEntityToEdict((CBaseEntity *)entity);

	if (edict)
	{
#if HX_LOG
		g_pSM->LogMessage(myself, "HxDefibStart: edict=%p idx=%d", edict, gamehelpers->IndexOfEdict(edict));
#endif

		if (g_DefibFix.GetCandidate() == -1)
		{
#if HX_LOG
			g_pSM->LogMessage(myself, "Труп удаляется %d", edict);
#endif
			engine->RemoveEdict(edict);
			return;
		}
	}

#if HX_LOG
	else
	{
		g_pSM->LogMessage(myself, "HxDefibStart: edict=NULL (entity=%p)", entity);
	}

	g_pSM->LogMessage(myself, "HxDefibStart passthru: reserved=%d player=%p entity=%p reserved2=%f", reserved, player, entity, reserved2);
#endif

	DETOUR_MEMBER_CALL(HxDefibStart)(reserved, player, entity, reserved2);
}

DETOUR_DECL_MEMBER2(HxDefibEnd, void, void *, player, void *, entity)
{
#if HX_LOG
	g_pSM->LogMessage(myself, "HxDefibEnd: player=%p, entity=%p", player, entity);
#endif

	if (!entity)
	{
#if HX_LOG
		g_pSM->LogMessage(myself, "HxDefibEnd: entity=0 return");
#endif
		return;
	}

	edict_t *edict = gameents->BaseEntityToEdict((CBaseEntity *)entity);

	if (edict)
	{
#if HX_LOG
		g_pSM->LogMessage(myself, "HxDefibEnd: edict=%d", edict);
#endif
		g_DefibFix.iDefib = 1;
	}

#if HX_LOG
	else
	{
		g_pSM->LogMessage(myself, "HxDefibEnd: edict=0");
	}

#endif

	DETOUR_MEMBER_CALL(HxDefibEnd)(player, entity);
}

DETOUR_DECL_STATIC1(HxDeathModel, CBaseEntity *, void *, bplayer)
{
#if HX_LOG
	g_pSM->LogMessage(myself, "HxDeathModel enter");
#endif

	if (!bplayer)
	{
#if HX_LOG
		g_pSM->LogMessage(myself, "HxDeathModel: bplayer=0 return");
#endif
		return 0;
	}

	int client = 0;
	edict_t *pEdict = gameents->BaseEntityToEdict((CBaseEntity *)bplayer);

	if (pEdict)
	{
		client = gamehelpers->IndexOfEdict(pEdict);
	}

	CBaseEntity *result = DETOUR_STATIC_CALL(HxDeathModel)(bplayer);

	if (result && pEdict && client > 0)
	{
		ICollideable *pColl = pEdict->GetCollideable();

		if (pColl)
		{
			Vector PlayerOrigin = pColl->GetCollisionOrigin();
			CBaseEntity__SetAbsOrigin(result, &PlayerOrigin);

#if HX_LOG
			g_pSM->LogMessage(myself, "HxDeathModel: origin (client=%d)", client);
#endif
		}
	}

#if HX_LOG
	else
	{
		g_pSM->LogMessage(myself, "HxDeathModel: result=0 (bplayer=%p, edict=%p, client=%d)", bplayer, pEdict, client);
	}

#endif

	return result;
}

void DefibFix::RemoveHooks(void)
{
	if (hg_getPlayer)
	{
#if HX_LOG
		g_pSM->LogMessage(myself, "unhook getPlayer");
#endif
		hg_getPlayer->Destroy();
		hg_getPlayer = NULL;
	}

	if (hg_defibStart)
	{
#if HX_LOG
		g_pSM->LogMessage(myself, "unhook defibStart");
#endif
		hg_defibStart->Destroy();
		hg_defibStart = NULL;
	}

	if (hg_defibEnd)
	{
#if HX_LOG
		g_pSM->LogMessage(myself, "unhook defibEnd");
#endif
		hg_defibEnd->Destroy();
		hg_defibEnd = NULL;
	}

	if (hg_deadPlayer)
	{
#if HX_LOG
		g_pSM->LogMessage(myself, "unhook deadPlayer");
#endif
		hg_deadPlayer->Destroy();
		hg_deadPlayer = NULL;
	}
}

bool DefibFix::SetupHooks()
{
	CDetourManager::Init(g_pSM->GetScriptingEngine(), hg_conf);

	if (!hg_conf->GetMemSig("CBaseEntity::SetAbsOrigin", (void **)&CBaseEntity__SetAbsOrigin))
	{
		RemoveHooks();
		return false;
	}

	hg_getPlayer = DETOUR_CREATE_STATIC(HxPlayerSpawn, "GetPlayerByCharacter");
	hg_defibStart = DETOUR_CREATE_MEMBER(HxDefibStart, "DefibrillatorOnStartAction");
	hg_defibEnd = DETOUR_CREATE_MEMBER(HxDefibEnd, "DefibrillatorOnActionComplete");
	hg_deadPlayer = DETOUR_CREATE_STATIC(HxDeathModel, "CSurvivorDeathModel::Create");

	if (CBaseEntity__SetAbsOrigin && hg_getPlayer && hg_defibStart && hg_defibEnd && hg_deadPlayer)
	{
		hg_getPlayer->EnableDetour();
		hg_defibStart->EnableDetour();
		hg_defibEnd->EnableDetour();
		hg_deadPlayer->EnableDetour();
		return true;
	}

	RemoveHooks();
	return false;
}

bool DefibFix::SDK_OnMetamodLoad(ISmmAPI *ismm, char *error, size_t maxlen, bool late)
{
	GET_V_IFACE_CURRENT(GetEngineFactory, engine, IVEngineServer, INTERFACEVERSION_VENGINESERVER);
	GET_V_IFACE_ANY(GetServerFactory, gameents, IServerGameEnts, INTERFACEVERSION_SERVERGAMEENTS);

	return true;
}

bool DefibFix::SDK_OnLoad(char *error, size_t maxlength, bool late)
{
	iDefib = 0;
	iIgnored = 0;

	char conf_error[255] = {0};

	if (!gameconfs->LoadGameConfigFile(GAMEDATA_FILE, &hg_conf, conf_error, sizeof(conf_error)))
	{
		snprintf(error, maxlength, "Проблема с defibfix.txt: %s", conf_error);
		return false;
	}

	if (!SetupHooks())
	{
		snprintf(error, maxlength, "Проблема с offset");
		gameconfs->CloseGameConfigFile(hg_conf);
		hg_conf = NULL;
		return false;
	}

	return true;
}

void DefibFix::SDK_OnUnload()
{
	RemoveHooks();

	if (hg_conf)
	{
		gameconfs->CloseGameConfigFile(hg_conf);
		hg_conf = NULL;
	}
}
