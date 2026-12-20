// ADDED (evilengine, --allgames): generated from Rise of the Underminer's in2/zHudExperiencePointMeter.cpp, then adapted to build on
// Ratatouille's engine; changes are marked ADDED (evilengine. Part of the Rise of the Underminer player layer
// (namespace in2, see zIN2Player.h and docs/allgames.md).
#if ALLGAMES_SUPPORT

#include "xCommon.h"
#include "zHudExperiencePointMeter.h"
#include "xEvent.h"
#include "xGlobals.h"
#include "allgames/in2/zIN2Player.h"
#include "zEvent.h"
#include "zUI.h"
#include "zUICustomHUD.h"
#include <stdio.h>


namespace in2
{
namespace zHud {

ExperiencePointMeter::ExperiencePointMeter()
{
    m_nExpPoints = 0;
    m_nExpPointsToUpgrade = 0;
    m_nCharacter = 0;
}

void ExperiencePointMeter::SetExpPoints(S32 points)
{
    if (m_nExpPoints != points) {
        switch (m_nCharacter) {
        case 1:
            if (((zCommonPlayer*)CURPLAYERS.GetMrI())->GetAvailableUpgradePoints() &&
                (pUICustomHUDManager && pUICustomHUDManager->IsHUDOn()) &&
                !pUICustomHUDManager->GetMRIMasterCheat()) {
                if (pUICustomHUDManager) pUICustomHUDManager->PressToUpgradeMRI(true);
            }
            if ((pUICustomHUDManager && pUICustomHUDManager->IsHUDOn())) {
                if (pUICustomHUDManager) pUICustomHUDManager->SetExpPointsRatioMRI((F32)points / (F32)(points + m_nExpPointsToUpgrade));
                if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDMRIExpPointsChange);
            }
            break;
        case 2:
            if (((zCommonPlayer*)CURPLAYERS.GetFrozone())->GetAvailableUpgradePoints() &&
                (pUICustomHUDManager && pUICustomHUDManager->IsHUDOn()) &&
                !pUICustomHUDManager->GetFROMasterCheat()) {
                if (pUICustomHUDManager) pUICustomHUDManager->PressToUpgradeFRO(true);
            }
            if ((pUICustomHUDManager && pUICustomHUDManager->IsHUDOn())) {
                if (pUICustomHUDManager) pUICustomHUDManager->SetExpPointsRatioFRO((F32)points / (F32)(points + m_nExpPointsToUpgrade));
                if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDFROExpPointsChange);
            }
            break;
        }
    }
    m_nExpPoints = points;
}

void ExperiencePointMeter::SetExpPointsToUpgrade(S32 points)
{
    if (m_nExpPointsToUpgrade != points) {
        switch (m_nCharacter) {
        case 1:
            if ((pUICustomHUDManager && pUICustomHUDManager->IsHUDOn())) {
                if (pUICustomHUDManager) pUICustomHUDManager->SetExpPointsRatioMRI((F32)m_nExpPoints / (F32)(points + m_nExpPoints));
                if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDMRIExpPointsToUpgradeChange);
            }
            break;
        case 2:
            if ((pUICustomHUDManager && pUICustomHUDManager->IsHUDOn())) {
                if (pUICustomHUDManager) pUICustomHUDManager->SetExpPointsRatioFRO((F32)m_nExpPoints / (F32)(points + m_nExpPoints));
                if (pUICustomHUDManager) zEntEvent(pUICustomHUDManager->GetUI(), eEventUIHUDFROExpPointsToUpgradeChange);
            }
            break;
        }
    }
    m_nExpPointsToUpgrade = points;
}

void ExperiencePointMeter::setup()
{
}

void ExperiencePointMeter::update(F32)
{
    sprintf(text, "%d/%d", m_nExpPoints, m_nExpPoints + m_nExpPointsToUpgrade);
    if (m_nCharacter == 1) {
        if ((pUICustomHUDManager && pUICustomHUDManager->GetMRIMasterCheat())) {
            sprintf(text, "%d/%d", MAX_EXP_POINTS, MAX_EXP_POINTS);
        }
        if (pUICustomHUDManager) pUICustomHUDManager->SetExpPointsTextPLY1(text);
    } else {
        if ((pUICustomHUDManager && pUICustomHUDManager->GetFROMasterCheat())) {
            sprintf(text, "%d/%d", MAX_EXP_POINTS, MAX_EXP_POINTS);
        }
        if (pUICustomHUDManager) pUICustomHUDManager->SetExpPointsTextPLY2(text);
    }
}

void ExperiencePointMeter::reset()
{
}

void ExperiencePointMeter::show()
{
}

void ExperiencePointMeter::hide()
{
}

void ExperiencePointMeter::destroy()
{
}

void ExperiencePointMeter::render()
{
}

} // namespace zHud

} // namespace in2

#endif
