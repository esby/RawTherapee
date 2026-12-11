/*
 *  This file is part of RawTherapee.
 *
 *  Copyright (c) 2004-2010 Gabor Horvath <hgabor@rawtherapee.com>
 *
 *  RawTherapee is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  RawTherapee is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with RawTherapee.  If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef __RTENVIRONMENT__
#define __RTENVIRONMENT__

#include <functional>
#include <memory>
#include <gtkmm.h>
#include <glibmm.h>
#include "../rtengine/rtengine.h"
#include "../rtengine/procparams.h"
#include "rtdef.h"
#include "guiutils.h"
#include "movabletoolpanel.h"
//include "toolplanel.h"
#include "variable.h"
#include "profilepanel.h"

#define ENV_STATE_IN_FAV    'F'
#define ENV_STATE_IN_NORM   'N'
#define ENV_STATE_IN_TRASH  'T'

#define PANEL_ON_UNDEF -1
#define PANEL_ON_FAVORITE 0
#define PANEL_ON_NORMAL 1
#define PANEL_ON_TRASH 2


// Nomenclature note:
// a "box" is either a tab containing toolpanels or a tool(panel) containing other tool(panel)s.
// a panel is a tool(panel).




// the Environment is a class containing several information.
// the list of toolPanels.
// the list of corresponding expanders.
// the list of toolVbox 
// other information

// there are several instances of Environement inside the application, usually one per editor window and one for the main application.

class WBProvider;

// access to the processing parameters of the editor, for TTShare (implemented by ToolPanelCoordinator)
class EsbyParamsAccess
{
  public:
    virtual ~EsbyParamsAccess() = default;
    virtual bool esbyGetParams(rtengine::procparams::ProcParams& params) = 0;
    // the tools read the parameters, then the change is processed as a change of a tool (history entry)
    virtual void esbyApplyParams(const rtengine::procparams::ProcParams& params, const rtengine::ProcEvent& event,
                                 const Glib::ustring& descr) = 0;
};
class EsbySharedVariables;

class Environment {
  protected:
     std::vector<ToolPanel*>& toolPanels;
     std::vector<MyExpander*>& expList;
     std::vector<ToolVBox*> boxList; // this is used only by ttsaver
     ToolVBox* favoritePanel;
     ToolVBox* trashPanel;
     Gtk::Notebook* toolPanelNotebook;
     std::vector<RtVariable*> varList;
     int customVariableCount; // for creating unique custom variable
     ProfilePanel* profilepanel ;
     std::unique_ptr<EsbySharedVariables> sharedVars; // created at the first use

  public:
     int envId;
     char state;
     int prevState;
     // this can be customized in theory - panel can be moved to bottom instead of top when moving left.
     bool moveLeftToBottom;
     bool moveRightToTop;
     bool disableSwitchPageReaction;
     bool metadataState;
     bool doLog;

     Environment(std::vector<ToolPanel*>& _toolPanels,  std::vector<MyExpander*>& _expList); 

     virtual ~Environment() ;

     MovableToolPanel*  getPanel(Glib::ustring name);
     ToolPanel*  getPanel(int pos);     
     std::vector<ToolPanel*> getToolPanels() { return toolPanels; }
     void setMetadataState(bool b) {metadataState = b;}
     bool getMetadataState() {return metadataState;}
     int getId() { return envId; }

     MyExpander* getExpander(int pos);
     size_t countExpander();
     
     size_t countPanel();
     void setFavoritePanel(ToolVBox* p);

     // resynchronizes the panel layout with the tab currently displayed (set by ToolPanelCoordinator)
     std::function<void()> resyncCallback;
     void setResyncCallback(std::function<void()> cb) { resyncCallback = cb; }
     void resyncWithCurrentPage() { if (resyncCallback) resyncCallback(); }
     void setTrashPanel(ToolVBox* p);

     void setToolPanelNotebook(Gtk::Notebook* _toolPanelNotebook) { toolPanelNotebook = _toolPanelNotebook;}
     Gtk::Notebook* getToolPanelNotebook() {return toolPanelNotebook; }

     void registerPanel(Gtk::Box* where, ToolPanel* panel, int level);
     void addVBox(ToolVBox* box);
     std::vector<ToolVBox*> getVBoxList() { return boxList; }
    
     void reAttachPanel(ToolPanel *panel, ToolVBox* box, int pos);
     void setFavoritePos(ToolPanel *panel, int pos);

     ToolVBox* getFavoritePanel() { return favoritePanel; }

     // white balance of the camera for the current image (ToolPanelCoordinator), used by TTSeriesWB
     WBProvider* wbProvider = nullptr;
     void setWBProvider(WBProvider* p) { wbProvider = p; }
     WBProvider* getWBProvider() { return wbProvider; }

     // parameters of the editor (TTShare): access, and the changes, from a tool (fromPanel) or
     // from a profile (image opened, history, paste...)
     EsbyParamsAccess* paramsAccess = nullptr;
     void setParamsAccess(EsbyParamsAccess* p) { paramsAccess = p; }
     EsbyParamsAccess* getParamsAccess() { return paramsAccess; }
     // several tools listen (TTShare, TTSeriesExposure)
     sigc::signal<void, const rtengine::procparams::ProcParams&, const rtengine::ProcEvent&, bool> paramsChangedSignal;
     void notifyParamsChanged(const rtengine::procparams::ProcParams& params, const rtengine::ProcEvent& ev, bool fromPanel)
     {
       paramsChangedSignal.emit(params, ev, fromPanel);
     }
     // > 0: the changes are made by a tool for this image only (TTSeriesExposure, a change received
     // by TTShare): they are not shared
     int shareSuppressed = 0;
     // a shared key ("Section/Key") the current image does not take part in (TTSeriesWB: white balance
     // of a photo without flash): its changes are neither sent nor received. Not set: every key
     std::function<bool(const std::string&)> shareKeyFilter;
     // shared changes not applied yet to the image (TTShare: state loading, changes waiting for the
     // focus): a save waits for them, until shareIdle
     std::function<bool()> shareBusy;
     sigc::signal<void> shareIdle;
     ToolVBox* getTrashPanel() { return trashPanel; }

     //variables related code follow

     size_t countVar(){return varList.size();}
     RtVariable* getVariable(int pos);
     RtVariable* getVariableByName(Glib::ustring name);
     RtVariable* findOrCreateVariable(const Glib::ustring& name);
     // shared variables of the opened image (esby server), see esbysharedvars.h
     EsbySharedVariables* sharedVariables();

     Glib::ustring getVariableName(int pos);
 
     // create a custom variable and return its name
     Glib::ustring invokeCustomVariable();

     void setVar(Glib::ustring name, Glib::ustring value);
     // empties the variables whose name starts with prefix
     // (they are not deleted: a tool may still hold a pointer to them)
     void clearVarsWithPrefix(const Glib::ustring& prefix);
     void setVar(Glib::ustring name, int value);
     void setVar(Glib::ustring name, double value);
     void setVar(Glib::ustring name, bool value);

     Glib::ustring getVarAsString(Glib::ustring name);
     int getVarAsInt(Glib::ustring name);
     double getVarAsDouble(Glib::ustring name);
     bool getVarAsBool(Glib::ustring name);

     Glib::ustring getExifVariable(Glib::ustring name);

     void setProfilePanel(ProfilePanel* _profilep);
     ProfilePanel* getProfilePanel();

     int getEnvRef();
  
};

#endif
