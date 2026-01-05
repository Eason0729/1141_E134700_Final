Create a cmake project for airline tycoon simulator

# Stack: cmake freeglut glu32 opengl32 glew32 jpeg

# Description

Airline3000 is a turn-based airline management simulation game.

- main screen
    - Globe
        - earth in center
        - cities(red dot)
    - Info: cash on top-left
    - Breadcrumb
        - manage aircraft button
        - next turn button
        - manage routes
- setup flight UI
- Manage aircraft
    - TabHeader: Owned aircraft/Buy/Back to main screen
    - List
        - Owned aircraft: a list of aircraft
        - Buy: a list of aircraft with buy buttons
- Manage routes
    - TabHeader: Back
    - List: list of routes, with button(remove routes)
- Setup route
    - Select aircraft
    - TabHeader: Back/select aircraft/select services/create
    - create button only shown if at least one aircraft is selected
    - List
        - select aircraft: list of selected aircraft(one)
        - select services: list of selected services(many)
        
    
## Architecture

### UI(contain rendering logic, one of each file)

> Don't design plain-text UI, always put text inside rectangle box

- Globe: render globe with a lot of dot(comes in different color)
    - can scale
    - dot scale with globe
- Info: a 2D rectangle box, with text inside on top-left.
- List: render a Table, a table may contain text and botton, some row mays be selected, rows may overflow(scroll)
- TabHeader: a List of Tab on top
- Breadcrumb: a List of circle button on bottom-right

### Utils(plan your design)
- math
- csv parser
- 

### Game(class, one per file)

- Game: state machine, manage current state(which tab we are/current tab state)
- Various Tab: For example, class SetupRouteTab should has member like `vector<share_ptr<Route>> selected_routes`
    
- Routes
- Route: calculate income with aircraft(pricer the better)/services
- Aircrafts
- Aircraft

## Note

- Scale UI with env var(`GTK_SCALE`), default to a const(2.0) if not found.
- Actually compile and run the program to check for error.
- bitmap characters cannot be resized since they are given in pixels. Try use a stroke character or string with one of the following functions: glutStrokeCharacter, glutStrokeString.
- a routes can have multiple aircrafts
- carefully handle lifecycle, follow RAII and comment on their usage(when to release). Prefer usage of shared_ptr if lifecycle is hard.
