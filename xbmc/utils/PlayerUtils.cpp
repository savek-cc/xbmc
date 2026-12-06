/*
 *  Copyright (C) 2022 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include "PlayerUtils.h"

#include "FileItem.h"
#include "ServiceBroker.h"
#include "application/ApplicationPlayer.h"
#include "cores/playercorefactory/PlayerCoreFactory.h"
#include "music/MusicUtils.h"
#include "settings/AdvancedSettings.h"
#include "settings/SettingsComponent.h"
#include "utils/Variant.h"
#include "video/VideoFileItemClassify.h"
#include "video/guilib/VideoGUIUtils.h"

#include <algorithm>

using namespace KODI;

bool CPlayerUtils::IsItemPlayable(const CFileItem& itemIn)
{
  const CFileItem item(itemIn.GetItemToPlay());

  // General
  if (item.IsParentFolder())
    return false;

  // Plugins
  if (item.IsPlugin() && item.GetProperty("isplayable").asBoolean())
    return true;

  // Music
  if (MUSIC_UTILS::IsItemPlayable(item))
    return true;

  // Movies / TV Shows / Music Videos
  if (VIDEO::UTILS::IsItemPlayable(item))
    return true;

  //! @todo add more types on demand.

  return false;
}

void CPlayerUtils::AdvanceTempoStep(const std::shared_ptr<CApplicationPlayer>& appPlayer,
                                    TempoStepChange change)
{
  const auto advancedSettings = CServiceBroker::GetSettingsComponent()->GetAdvancedSettings();
  const float step = advancedSettings->m_tempoStep;
  const float currentTempo = appPlayer->GetPlayTempo();
  switch (change)
  {
    case TempoStepChange::INCREASE:
      appPlayer->SetTempo(currentTempo + step);
      break;
    case TempoStepChange::DECREASE:
      appPlayer->SetTempo(currentTempo - step);
      break;
    case TempoStepChange::INCREASE_WRAPPING:
      // the margin absorbs float error, tempos are rounded to 0.01 anyway
      if (currentTempo + step > advancedSettings->m_maxTempo + 0.01f)
        appPlayer->SetTempo(1.0f);
      else
        appPlayer->SetTempo(currentTempo + step);
      break;
    case TempoStepChange::DECREASE_TO_NORMAL:
      appPlayer->SetTempo(std::max(currentTempo - step, 1.0f));
      break;
  }
}

std::vector<std::string> CPlayerUtils::GetPlayersForItem(const CFileItem& item)
{
  const CPlayerCoreFactory& playerCoreFactory{CServiceBroker::GetPlayerCoreFactory()};

  std::vector<std::string> players;
  if (VIDEO::IsVideoDb(item))
  {
    //! @todo CPlayerCoreFactory and classes called from there do not handle dyn path correctly.
    CFileItem item2{item};
    item2.SetPath(item.GetDynPath());
    playerCoreFactory.GetPlayers(item2, players);
  }
  else
  {
    playerCoreFactory.GetPlayers(item, players);
  }

  return players;
}

bool CPlayerUtils::HasItemMultiplePlayers(const CFileItem& item)
{
  return GetPlayersForItem(item).size() > 1;
}
