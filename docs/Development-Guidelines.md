
# Development Guidelines

> The following guidelines have been devised for the project development.
> The defined guidelines will keep on updating as the need arises and projects mature.

<hr>


- [Environments](#environments)
- [Structure and Naming](#structure-and-naming)
- [Code style](#code-style)
- [Documentation](#documentation)
- [Git](#git)
  - [Some Git rules](#some-git-rules)
  - [Git workflow](#git-workflow)
  - [Writing good commit messages](#writing-good-commit-messages)
- [Licensing](#licensing)

<a name="environments"></a>

## 1. Environments

![Environments](/images/laptop.png)

A minimum of **Qt 6.8** and **CMake 3.22** is required for all platforms. Qt must be installed using the **Qt Online Installer** with the **MinGW** compiler components selected.

### Windows:
- **Compiler:** MinGW

### Linux:
- **Compiler:** MinGW

### MacOS:
- **Compiler:** MinGW
- **Additional Requirements:** Xcode is additionally required for macOS development and deployment.
<a name="structure-and-naming"></a>

## 2. Structure and Naming

![Structure and Naming](/images/folder-tree.png)

1. Always create a new project in a directory without white paces. This ensures cross-platform compatibility
2. File names should be relevant and self explanatory.
3. Avoid using long names for files and folders where possible.
4. **C++ File Naming**: All C++ source (`.cpp`) and header (`.h`) files must use `kebab-case.ext` (all lowercase, words separated by hyphens).
    * _Exception:_ The entry point file remains `main.cpp`.
5. **QML File Naming**: Qt's QML files should always use `PascalCase.qml` (every word capitalized).
    * _Screens:_ Top-level application screens must be prefixed with `Screen` (e.g., `ScreenHome.qml`, `ScreenTerminal.qml`).
    * _Popups/Dialogs:_ Modal dialogs or popups must be prefixed with `Popup` (e.g., `PopupConnections.qml`, `PopupSettings.qml`).
    * _Core Components:_ Low-level, reusable UI elements should be prefixed with `Core` (e.g., `CoreButton.qml`, `CoreInput.qml`).
    * _Exception:_ The application entry point remains `main.qml`.
6. **Asset File Naming**: All asset files (images, icons, fonts) must use `kebab-case.ext` (all lowercase, words separated by hyphens).
    * _Examples:_ `logo-dark.png`, `arrow-down.svg`, `open-sans-regular.ttf`.
    * _Organization:_ Group assets into relevant subdirectories based on their usage or type (e.g., `icons/actions/`, `icons/navigation/`).
7. When adding a new component, the relevant component `qmldir` files should be updated.
8. All Qt based projects will have the following structure rooted in `src/`:

  ```
  src/
  ├── app/
  |   |__ init/
  |   |__ main.cpp
  |   |__ CMakeLists.txt
  |
  ├── assets/
  |   ├── fonts/
  |   |   |__ open-sans-regular.ttf
  |   |
  |   ├── icons/
  |   |   ├── actions/
  |   |   ├── navigation/
  |   |   └── protocol/
  |   |
  |   └── images/
  |       |__ logo-dark.png
  |
  ├── modules/
  |   ├── core/
  |   |   ├── plugin-manager/
  |   |   ├── protocol-interface/
  |   |   ├── session-manager/
  |   |   └── terminal-engine/
  |   |
  |   └── plugins/
  |       ├── serial/
  |       └── ssh-client/
  |
  └── qml/
      ├── components/
      |   ├── application/
      |   |   |__ Layout/
      |   |   |__ SessionView/
      |   |
      |   └── core/
      |       |__ CoreButton.qml
      |       |__ CoreInput.qml
      |
      ├── popups/
      |   |__ PopupConnections.qml
      |   |__ PopupSettings.qml
      |
      ├── screens/
      |   |__ ScreenHome.qml
      |   |__ ScreenTerminal.qml
      |
      |__ main.qml
      |__ CMakeLists.txt
  ```
<a name="code-style"></a>

## 3. Code style

![Code style](/images/code-style.png)

1. Always comment where necessary, especially on sections with complex implementation.

  _Why:_

  > Comments help your fellow developers to understand the code you have written. This is very helpful if they are debugging the code section written by you.

2. Always keep the comments relevant as code changes and remove commented blocks of code.

  _Why:_

  > Your code should be as readable as possible, you should get rid of anything distracting. If you refactored a function, don't just comment out the old one, remove it.

3. Use Doxygen commenting for functions and classes. Most IDEs support auto detection of doxygen comment.

---

4. **C++ Class Structure & Naming:**
  - **Classes & Structs:** Use `PascalCase`.
  - **Functions & Methods:** Use `camelCase`.
  - **Signals & Slots:** Use `camelCase`.
  - **Variables:**
    - _Local Variables & Parameters:_ Use `camelCase`.
    - _Private member variables:_ Must be prefixed with `m_` followed by `camelCase` (e.g., `m_sshMutex`).
  - **Access Specifiers:** Private functions and private members must be separated by using an additional `private:` access specifier block.
  - **Inheritance:** `QObject` inheritance must follow proper Qt style (e.g., inherit `QObject` first).

5. **C++ Header Ordering Rule:**
   Inside a C++ class definition, the declarations must strictly follow this top-to-bottom order:
   1. `Q_OBJECT` / `QML_ELEMENT` / `QML_SINGLETON` macros
   2. `private` structs
   3. `Q_PROPERTY` declarations
   4. `public` ENUMs
   5. `public` structs
   6. Constructors / destructors
   7. `Q_INVOKABLE` methods
   8. `public` functions
   9. `public` getter / setters
   10. `protected` members/methods
   11. `private` functions
   12. `signals`
   13. `protected signals` (if applicable)
   14. `private signals` (if applicable)
   15. `private` members (variables)

   **Example Header Structure:**
   ```cpp
   class ExampleClass : public QObject {
       Q_OBJECT
       QML_ELEMENT

   private:
       struct InternalData {
           int id;
       };

       Q_PROPERTY(bool isActive READ isActive WRITE setActive NOTIFY isActiveChanged)

   public:
       enum class Status { Ok, Error };

       struct Config {
           QString name;
       };

       explicit ExampleClass(QObject* parent = nullptr);
       ~ExampleClass();

       Q_INVOKABLE void startProcess();

       void updateState();

       bool isActive() const;
       void setActive(bool active);

   protected:
       void virtual helperMethod();

   private:
       void internalCalculation();

   signals:
       void isActiveChanged();

   protected signals:
       void internalStateChanged();

   private signals:
       void dataProcessed();

   private:
       bool m_isActive = false;
       InternalData m_data;
   };
   ```
   
6. **QML Structure & Formatting:**
  - **Imports:** Group imports at the top. Standard `QtQuick` imports first, followed by custom modules.
  - **Property Order:** Within any QML object, properties must be declared in the following top-to-bottom order:
    1.  `id` (Must always be the very first property).
    2.  Standard QML properties (e.g., `width`, `height`, `color`).
    3.  Custom `property` declarations.
    4.  Custom `signal` declarations.
    5.  Object groupings (e.g., `anchors { ... }`, `border { ... }`, `font { ... }`).
    6.  Signal handlers (e.g., `onClicked:`, `onTextChanged:`).
    7.  Child objects and visual components.
    8.  JavaScript functions.
  - **Grouped Notation:** Prefer grouped object notation for anchors, borders, fonts, etc., over dot notation to improve readability.
  - **Whitespace:** Add a blank line between logically distinct parts of the layout, such as between standard properties and anchors, or between different child components.

  **Example QML Structure:**
  ```qml
  import QtQuick
  import QtQuick.Controls

  import Cosmonix.Assets
  import Cosmonix.Components

  Rectangle {
      id: root
      width: 200
      height: 100
      color: isActive ? "blue" : "gray"
      radius: 8

      property string titleText: "Default Title"
      property bool isActive: false

      signal customActionTriggered()

      border {
          color: "black"
          width: 2
      }

      anchors {
          centerIn: parent
          margins: 16
      }

      onClicked: customActionTriggered()

      Text {
          id: titleLabel
          text: root.titleText
          color: "white"

          font {
              pixelSize: 16
              bold: true
          }

          anchors {
              centerIn: parent
          }
      }

      function toggleActive() {
          isActive = !isActive;
      }
  }
  ```

7. `PascalCase` applies to all of the following:

## 4. Documentation

![Documentation](/images/documentation.png)

We use **Doxygen** to automatically document the C++ codebase. All public and protected classes, methods, and properties must be documented appropriately to ensure maintainability and auto-generation of the documentation.

### Documentation Rules
- **File Placement:** Doxygen documentation must **always** be placed in the source files (`.cpp`), **never** in the header files (`.h`). This prevents header clutter and keeps implementation details conceptually close to the documentation.
- **Style:** Use the Javadoc-style multi-line comments `/** ... */` for code blocks, or `///` for single-line brief comments.
- **Required Tags:**
  - `@brief`: A short, single-sentence summary of the function, class, or property.
  - `@param`: Document every parameter the function takes, detailing its purpose.
  - `@return`: Describe what the function returns (omit if the function is `void`).

### Example Doxygen Formatting
```cpp
// In ssh-session.cpp

/**
 * @brief Connects to the remote server using the provided credentials.
 * 
 * This method initializes the libssh session, sets the required options
 * (host, port), and attempts to establish the TCP connection.
 * 
 * @param host The hostname or IP address of the server.
 * @param port The SSH port (usually 22).
 * @return true if the connection was actively initiated, false otherwise.
 */
bool SSHSession::connectToServer(const QString& host, int port) {
    if (!m_ssh) return false;
    // Implementation...
    return true;
}
```

<a name="git"></a>

## 5. Git

![Git](/images/branching.png)
<a name="some-git-rules"></a>

### 5.1 Some Git rules

WE will be using the [Feature-branch-workflow](https://www.atlassian.com/git/tutorials/comparing-workflows#feature-branch-workflow), which means that we will have a `main` branch, a `development` branch and various `feature/bugfix` branches.

- `main` branch:
  >Will contain the stable relase of our code

- `development` branch:
  >A copy of the main branch which will contain the latest (experimental/non-tested) features. Once stable or has certain milestones, it will be merged back into the main branch as a new release.

- `feature/bugfix` branch:
  >A copy of the development branch, where the developer will be working on a new feature. Once complete it will be merged back into the development branch
  >
  >Naming scheme: `<branch type>-<trello card number>-<developer name initials>`
  >
  >example-1: feature-15-HA (feature development as defined in trello card #15 by Hamzah Ayaz)
  >
  >example-2: bugfix-43-MI (bugfix based on issue defined in trello card #43 by Mustafa Imram)

These are a set of rules to keep in mind when working with git:

- Perform work in a feature branch.

  _Why:_

  > Because this way all work is done in isolation on a dedicated branch rather than the main branch. It allows you to submit multiple pull requests without confusion. You can iterate without polluting the master branch with potentially unstable, unfinished code. [read more...](https://www.atlassian.com/git/tutorials/comparing-workflows#feature-branch-workflow)

- Branch out from `develop`

  _Why:_

  > This way, you can make sure that code in master will almost always build without problems, and can be mostly used directly for releases (this might be overkill for some projects).

- Never push into `develop` or `master` branch. Make a Pull Request.

  _Why:_

  > It notifies team members that they have completed a feature. It also enables easy peer-review of the code and dedicates forum for discussing the proposed feature.

- Update your local `develop` branch and do an interactive rebase before pushing your feature and making a Pull Request.

  _Why:_

  > Rebasing will merge in the requested branch (`master` or `develop`) and apply the commits that you have made locally to the top of the history without creating a merge commit (assuming there were no conflicts). Resulting in a nice and clean history. [read more ...](https://www.atlassian.com/git/tutorials/merging-vs-rebasing)

- Resolve potential conflicts while rebasing and before making a Pull Request.
- Delete local and remote feature branches after merging.

  _Why:_

  > It will clutter up your list of branches with dead branches. It ensures you only ever merge the branch back into (`master` or `develop`) once. Feature branches should only exist while the work is still in progress.

- Before making a Pull Request, make sure your feature branch builds successfully and passes all tests (including code style checks).

  _Why:_

  > You are about to add your code to a stable branch. If your feature-branch tests fail, there is a high chance that your destination branch build will fail too. Additionally, you need to apply code style check before making a Pull Request. It aids readability and reduces the chance of formatting fixes being mingled in with actual changes.

- Use [this](./.gitignore) `.gitignore` file.

  _Why:_

  > It already has a list of system files that should not be sent with your code into a remote repository. In addition, it excludes setting folders and files for most used editors, as well as most common dependency folders.

- Protect your `develop` and `master` branch.

  _Why:_

  > It protects your production-ready branches from receiving unexpected and irreversible changes. read more... [GitHub](https://help.github.com/articles/about-protected-branches/), [Bitbucket](https://confluence.atlassian.com/bitbucketserver/using-branch-permissions-776639807.html) and [GitLab](https://docs.gitlab.com/ee/user/project/protected_branches.html)

<a name="git-workflow"></a>

### 5.2 Git workflow

Because of most of the reasons above, we use [Feature-branch-workflow](https://www.atlassian.com/git/tutorials/comparing-workflows#feature-branch-workflow) with [Interactive Rebasing](https://www.atlassian.com/git/tutorials/merging-vs-rebasing#the-golden-rule-of-rebasing) and some elements of [Gitflow](https://www.atlassian.com/git/tutorials/comparing-workflows#gitflow-workflow) (naming and having a develop branch). The main steps are as follows:

- For a new project, initialize a git repository in the project directory. **For subsequent features/changes this step should be ignored**.

  ```sh
  cd <project directory>
  git init
  ```

- Checkout a new feature/bug-fix branch.
  ```sh
  git checkout -b <branchname>
  ```
- Make Changes.

  ```sh
  git add <file1> <file2> ...
  git commit
  ```

  _Why:_

  > `git add <file1> <file2> ... ` - you should add only files that make up a small and coherent change.

  > `git commit` will start an editor which lets you separate the subject from the body.

  > Read more about it in _section 1.3_.

  _Tip:_

  > You could use `git add -p` instead, which will give you chance to review all of the introduced changes one by one, and decide whether to include them in the commit or not.

- Sync with remote to get changes you’ve missed.
  ```sh
  git checkout develop
  git pull
  ```
  _Why:_
  > This will give you a chance to deal with conflicts on your machine while rebasing (later) rather than creating a Pull Request that contains conflicts.
- Update your feature branch with latest changes from develop by interactive rebase.
  ```sh
  git checkout <branchname>
  git rebase -i develop
  ```

  _Tip:_

  > You could use `git rebase -i --autosquash develop` instead, which will squash all your commits to a single commit. Nobody wants many commits for a single feature in develop branch. [read more...](https://robots.thoughtbot.com/autosquashing-git-commits).
  
- If you don’t have conflicts, skip this step. If you have conflicts, [resolve them](https://help.github.com/articles/resolving-a-merge-conflict-using-the-command-line/) and continue rebase.
  ```sh
  git add <file1> <file2> ...
  git rebase --continue
  ```
- Push your branch. Rebase will change history, so you'll have to use `-f` to force changes into the remote branch. If someone else is working on your branch, use the less destructive `--force-with-lease`.
  ```sh
  git push -f
  ```
  _Why:_
  > When you do a rebase, you are changing the history on your feature branch. As a result, Git will reject normal `git push`. Instead, you'll need to use the -f or --force flag. [read more...](https://developer.atlassian.com/blog/2015/04/force-with-lease/)
- Make a Pull Request.
- Pull request will be accepted, merged and close by a reviewer.
- Remove your local feature branch if you're done.

  ```sh
  git branch -d <branchname>
  ```

  to remove all branches which are no longer on remote

  ```sh
  git fetch -p && for branch in `git branch -vv --no-color | grep ': gone]' | awk '{print $1}'`; do git branch -D $branch; done
  ```

<a name="writing-good-commit-messages"></a>

### 5.3 Writing good commit messages

Having a good guideline for creating commits and sticking to it makes working with Git and collaborating with others a lot easier. Here are some rules of thumb ([source](https://chris.beams.io/posts/git-commit/#seven-rules)):

1. Separate the subject from the body with a newline between the two.

  _Why:_

  > Git is smart enough to distinguish the first line of your commit message as your summary. In fact, if you try git shortlog, instead of git log, you will see a long list of commit messages, consisting of the id of the commit, and the summary only.

2. Limit the subject line to 50 characters and Wrap the body at 72 characters.

  _why_

  > Commits should be as fine-grained and focused as possible, it is not the place to be verbose. [read more...](https://medium.com/@preslavrachev/what-s-with-the-50-72-rule-8a906f61f09c)

3. Capitalize the subject line.
4. Do not end the subject line with a period.
5. Use [imperative mood](https://en.wikipedia.org/wiki/Imperative_mood) in the subject line.

  _Why:_

  > Rather than writing messages that say what a committer has done. It's better to consider these messages as the instructions for what is going to be done after the commit is applied on the repository. [read more...](https://news.ycombinator.com/item?id=2079612)

6. Use the body to explain **what** and **why** as opposed to **how**.

<a name="licensing"></a>

## 6. Licensing

![Licensing](/images/licensing.png)

Make sure you use resources that you have the rights to use. If you use libraries, remember to look for MIT, Apache or BSD but if you modify them, then take a look at the license details. Copyrighted images and videos may cause legal problems.

---

Sources:
[RisingStack Engineering](https://blog.risingstack.com/),
[Mozilla Developer Network](https://developer.mozilla.org/),
[Heroku Dev Center](https://devcenter.heroku.com),
[Airbnb/javascript](https://github.com/airbnb/javascript),
[Atlassian Git tutorials](https://www.atlassian.com/git/tutorials),
[Apigee](https://apigee.com/about/blog),
[Wishtack](https://blog.wishtack.com)

Icons by [icons8](https://icons8.com/)

Guideline template by: [elsewhencode](https://github.com/elsewhencode/project-guidelines)
