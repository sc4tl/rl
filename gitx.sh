#!/usr/bin/env bash
# gitx.sh - interactive helper for common git tasks
#
# Usage:
#   ./gitx.sh                 -> interactive menu
#   ./gitx.sh <command> [...] -> run a command directly, e.g.
#   ./gitx.sh commit -t feat -m 'add login button'
#   ./gitx.sh log | diff | remote | config | unstage | status | help
set -uo pipefail

# ---------- colors & helpers ----------
if [[ -t 1 ]]; then
  C_RESET=$'\e[0m'; C_BOLD=$'\e[1m'; C_DIM=$'\e[2m'
  C_RED=$'\e[31m'; C_GREEN=$'\e[32m'; C_YELLOW=$'\e[33m'; C_BLUE=$'\e[34m'; C_CYAN=$'\e[36m'
else
  C_RESET=""; C_BOLD=""; C_DIM=""; C_RED=""; C_GREEN=""; C_YELLOW=""; C_BLUE=""; C_CYAN=""
fi

info()    { echo "${C_CYAN}$*${C_RESET}"; }
ok()      { echo "${C_GREEN}✔ $*${C_RESET}"; }
warn()    { echo "${C_YELLOW}⚠ $*${C_RESET}"; }
err()     { echo "${C_RED}✖ $*${C_RESET}" >&2; }
header()  { echo; echo "${C_BOLD}${C_BLUE}== $* ==${C_RESET}"; }
pause()   { [[ -t 0 ]] && read -rp "${C_DIM}Press Enter to continue...${C_RESET}" _ || true; }

confirm() {
  local answer
  read -rp "${C_YELLOW}$1 [y/N]: ${C_RESET}" answer
  [[ "$answer" =~ ^[Yy]([Ee][Ss])?$ ]]
}

ask() { # ask "Prompt" default -> echoes answer
  local answer
  read -rp "$1${2:+ [$2]}: " answer
  echo "${answer:-${2:-}}"
}

require_repo() {
  if ! git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
    err "Not inside a git repository."
    exit 1
  fi
}

current_branch() { git rev-parse --abbrev-ref HEAD; }

# ---------- commit (your script, as a function) ----------
commit_usage() {
  echo "Usage: $0 commit -t <feat|fix|docs|style|refactor|perf|test|chore|hotfix> -m <text> [-nt <text>] [-d <text>]"
  echo
  echo "Examples:"
  echo "  $0 commit -t feat -m 'add login button'"
  echo "  $0 commit -t fix -m 'resolve null reference' -d 'Handled empty case' -nt TASK-123"
  echo
  echo "Without flags, you are asked for each value interactively."
}

validTypes=(feat fix docs style refactor perf test chore hotfix)

cmd_commit() {
  local TYPE="" MESSAGE="" NEXT_TASK="" DETAILS=""

  if [ $# -gt 0 ]; then
    while [ $# -gt 0 ]; do
      case "$1" in
        -t) TYPE="${2:-}"; shift 2 ;;
        -m) MESSAGE="${2:-}"; shift 2 ;;
        -nt) NEXT_TASK="${2:-}"; shift 2 ;;
        -d) DETAILS="${2:-}"; shift 2 ;;
        -h|--help) commit_usage; return 0 ;;
        *) echo "Unknown option: $1"; commit_usage; return 1 ;;
      esac
    done
  else
    # Interactive mode
    header "Commit"
    if git diff --cached --quiet; then
      warn "Nothing is staged."
      git status --short
      if confirm "Stage ALL changes (git add -A)?"; then
        git add -A
      else
        info "Stage files with 'git add <file>' and try again."
        return 1
      fi
    fi
    info "Staged files:"
    git diff --cached --stat
    echo
    echo "Commit type:"
    PS3="Choose type (number): "
    select TYPE in "${validTypes[@]}"; do
      [[ -n "$TYPE" ]] && break
      echo "Invalid choice."
    done
    MESSAGE="$(ask "Message")"
    NEXT_TASK="$(ask "Next task (optional)")"
    DETAILS="$(ask "Details (optional)")"
  fi

  if [[ -z "$TYPE" || -z "$MESSAGE" ]]; then
    echo "Error: -t and -m are required."
    commit_usage
    return 1
  fi

  if [[ ! " ${validTypes[*]} " =~ " $TYPE " ]]; then
    echo "Invalid commit type. Use one of: ${validTypes[*]}"
    return 1
  fi

  local currentBranch commitMessage
  currentBranch="$(git rev-parse --abbrev-ref HEAD)"

  commitMessage="$TYPE($currentBranch): $MESSAGE"
  if [[ -n "$NEXT_TASK" ]]; then
    commitMessage+="-> $NEXT_TASK"
  fi
  if [[ -n "$DETAILS" ]]; then
    commitMessage+="

$DETAILS"
  fi

  git commit -m "$commitMessage" && ok "Committed: ${commitMessage%%$'\n'*}"
}

# ---------- status ----------
cmd_status() {
  header "Status ($(current_branch))"
  git status --short --branch
}

# ---------- logs ----------
LOG_FMT='%C(yellow)%h%C(reset) %C(green)%ad%C(reset) %C(bold blue)%an%C(reset)%C(auto)%d%C(reset) %s'

cmd_log() {
  header "Log"
  echo " 1) Graph, all branches (compact)"
  echo " 2) Current branch, last N commits"
  echo " 3) Detailed with changed files (stat)"
  echo " 4) History of a file (follows renames)"
  echo " 5) Commits not yet pushed"
  echo " 6) Commits by author"
  echo " 7) Search commit messages"
  echo " 8) Commits count per author"
  local c n f a q
  c="$(ask "Choice" 1)"
  case "$c" in
    1) git log --graph --all --date=short --pretty=format:"$LOG_FMT" ;;
    2) n="$(ask "How many" 20)"
       git log -n "$n" --date=short --pretty=format:"$LOG_FMT"; echo ;;
    3) n="$(ask "How many" 10)"
       git log -n "$n" --stat --date=format:'%Y-%m-%d %H:%M' \
         --pretty=format:"%n${C_BOLD}%h%C(reset) %C(green)%ad%C(reset) %C(blue)%an%C(reset)%n  %s%n" ;;
    4) f="$(ask "File path")"
       git log --follow -p --date=short --pretty=format:"$LOG_FMT" -- "$f" ;;
    5) if git rev-parse --abbrev-ref '@{u}' >/dev/null 2>&1; then
         git log '@{u}..HEAD' --date=short --pretty=format:"$LOG_FMT"; echo
       else
         warn "Current branch has no upstream."
       fi ;;
    6) a="$(ask "Author (part of name/email)")"
       git log --author="$a" --date=short --pretty=format:"$LOG_FMT"; echo ;;
    7) q="$(ask "Search text")"
       git log -i --grep="$q" --date=short --pretty=format:"$LOG_FMT"; echo ;;
    8) git shortlog -sne --all ;;
    *) err "Invalid choice" ;;
  esac
}

# ---------- diffs ----------
cmd_diff() {
  header "Diff"
  echo " 1) Unstaged changes"
  echo " 2) Staged changes (what will be committed)"
  echo " 3) All changes vs HEAD"
  echo " 4) Summary only (stat) of all changes"
  echo " 5) Word diff (good for text/docs)"
  echo " 6) Between two branches/commits"
  echo " 7) Current branch vs its upstream"
  echo " 8) Single file"
  echo " 9) Show one commit"
  local c a b f
  c="$(ask "Choice" 1)"
  case "$c" in
    1) git diff --color-moved ;;
    2) git diff --cached --color-moved ;;
    3) git diff HEAD --color-moved ;;
    4) git diff HEAD --stat ;;
    5) git diff HEAD --word-diff=color ;;
    6) a="$(ask "From" main)"; b="$(ask "To" HEAD)"
       git diff --stat "$a...$b"; echo
       confirm "Show full diff?" && git diff --color-moved "$a...$b" ;;
    7) if git rev-parse --abbrev-ref '@{u}' >/dev/null 2>&1; then
         git diff --stat '@{u}...HEAD'
       else
         warn "Current branch has no upstream."
       fi ;;
    8) f="$(ask "File path")"; git diff HEAD --color-moved -- "$f" ;;
    9) a="$(ask "Commit" HEAD)"; git show --stat --patch "$a" ;;
    *) err "Invalid choice" ;;
  esac
}

# ---------- remote / branches ----------
cmd_remote() {
  header "Remote & branch info"
  local branch upstream
  branch="$(current_branch)"
  echo "${C_BOLD}Local branch:${C_RESET}    $branch"
  if upstream="$(git rev-parse --abbrev-ref --symbolic-full-name '@{u}' 2>/dev/null)"; then
    echo "${C_BOLD}Tracking:${C_RESET}        $upstream"
    local counts behind ahead
    counts="$(git rev-list --left-right --count '@{u}...HEAD')"
    behind="${counts%%[[:space:]]*}"; ahead="${counts##*[[:space:]]}"
    echo "${C_BOLD}Ahead/Behind:${C_RESET}    ${C_GREEN}↑$ahead${C_RESET}  ${C_RED}↓$behind${C_RESET}  ${C_DIM}(since last fetch)${C_RESET}"
  else
    warn "No upstream set. Set it with: git push -u origin $branch"
  fi
  local def
  if def="$(git symbolic-ref --short refs/remotes/origin/HEAD 2>/dev/null)"; then
    echo "${C_BOLD}Remote default:${C_RESET}  $def"
  fi
  echo
  info "Remotes:"
  git remote -v
  echo
  info "Local branches (with upstream & last commit):"
  git branch -vv
}

cmd_branches() {
  header "Branches"
  echo " 1) Local branches sorted by last commit"
  echo " 2) Remote branches"
  echo " 3) Branches already merged into current"
  echo " 4) Switch branch"
  echo " 5) Create & switch to new branch"
  echo " 6) Delete merged local branches (asks first)"
  local c b
  c="$(ask "Choice" 1)"
  case "$c" in
    1) git for-each-ref --sort=-committerdate refs/heads \
         --format='%(color:yellow)%(refname:short)%(color:reset)|%(color:green)%(committerdate:relative)%(color:reset)|%(authorname)|%(contents:subject)' \
         | column -t -s '|' ;;
    2) git branch -r ;;
    3) git branch --merged ;;
    4) b="$(ask "Branch name")"; git switch "$b" ;;
    5) b="$(ask "New branch name")"; git switch -c "$b" ;;
    6) local merged
       merged="$(git branch --merged | grep -vE '^\*|^\s*(main|master|develop)\s*$' || true)"
       if [[ -z "$merged" ]]; then info "No merged branches to delete."; return 0; fi
       echo "$merged"
       confirm "Delete these branches?" && echo "$merged" | xargs git branch -d ;;
    *) err "Invalid choice" ;;
  esac
}

# ---------- config ----------
cmd_config() {
  header "Config"
  echo " 1) Effective config with origin (where each value comes from)"
  echo " 2) Repository (local) config only"
  echo " 3) Global config only"
  echo " 4) Your identity (user.name / user.email)"
  echo " 5) Get a specific key"
  echo " 6) Set a key for this repository"
  local c k v
  c="$(ask "Choice" 1)"
  case "$c" in
    1) git config --list --show-origin ;;
    2) git config --local --list ;;
    3) git config --global --list ;;
    4) echo "user.name  = $(git config user.name || echo '<not set>')"
       echo "user.email = $(git config user.email || echo '<not set>')" ;;
    5) k="$(ask "Key (e.g. core.editor)")"
       git config --show-origin --get-all "$k" || warn "Key '$k' not set." ;;
    6) k="$(ask "Key")"; v="$(ask "Value")"
       git config --local "$k" "$v" && ok "Set $k = $v (local)" ;;
    *) err "Invalid choice" ;;
  esac
}

# ---------- remove files/folders from a commit ----------
read_paths() { # fills global array PATHS
  local line
  read -rp "Path(s), space separated: " line
  # shellcheck disable=SC2206
  PATHS=($line)
  [[ ${#PATHS[@]} -gt 0 ]] || { err "No paths given."; return 1; }
}

cmd_unstage() {
  header "Remove file(s)/folder(s) from commit"
  echo " 1) Unstage (remove from next commit, keep changes)"
  echo " 2) Unstage everything"
  echo " 3) Remove from LAST commit (keep file on disk)"
  echo " 4) Stop tracking (git rm --cached, keep file on disk)"
  echo " 5) Undo last commit, keep all changes staged"
  echo " 6) Discard local changes in file(s)  ${C_RED}(destructive)${C_RESET}"
  local c
  c="$(ask "Choice")"
  case "$c" in
    1) git diff --cached --name-only
       read_paths || return 1
       git restore --staged -- "${PATHS[@]}" && ok "Unstaged: ${PATHS[*]}" ;;
    2) git restore --staged :/ && ok "Everything unstaged." ;;
    3) if ! git rev-parse -q --verify HEAD~1 >/dev/null; then
         err "Last commit is the first commit in the repo; use option 4 then amend."
         return 1
       fi
       info "Files in last commit:"
       git show --name-only --pretty=format: HEAD | sed '/^$/d'
       read_paths || return 1
       warn_if_pushed || return 1
       git reset -q HEAD~1 -- "${PATHS[@]}" || return 1
       if git diff --cached --quiet HEAD~1; then
         # Nothing left in the commit -> drop it instead of leaving it empty
         warn "No changes left in the last commit; removing the commit entirely."
         git reset -q --soft HEAD~1
       else
         git commit --amend --no-edit -q
       fi && ok "Removed from last commit (files still on disk, now unstaged): ${PATHS[*]}" ;;
    4) read_paths || return 1
       git rm -r --cached -- "${PATHS[@]}" &&
         ok "Untracked. Consider adding them to .gitignore, then commit." ;;
    5) warn_if_pushed || return 1
       git reset --soft HEAD~1 && ok "Last commit undone; changes are staged." ;;
    6) read_paths || return 1
       confirm "Really discard ALL local changes in: ${PATHS[*]}?" &&
         git restore --staged --worktree -- "${PATHS[@]}" && ok "Discarded." ;;
    *) err "Invalid choice" ;;
  esac
}

warn_if_pushed() {
  if git rev-parse --abbrev-ref '@{u}' >/dev/null 2>&1 &&
     git merge-base --is-ancestor HEAD '@{u}'; then
    warn "The last commit is already pushed. Rewriting it means you must force-push (git push --force-with-lease)."
    confirm "Continue anyway?" || return 1
  fi
}

# ---------- sync ----------
cmd_sync() {
  header "Fetch / Pull / Push"
  echo " 1) Fetch all & prune deleted remote branches"
  echo " 2) Pull with rebase"
  echo " 3) Push (sets upstream if missing)"
  echo " 4) Force push safely (--force-with-lease)"
  local c b
  c="$(ask "Choice" 1)"
  b="$(current_branch)"
  case "$c" in
    1) git fetch --all --prune ;;
    2) git pull --rebase --autostash ;;
    3) if git rev-parse --abbrev-ref '@{u}' >/dev/null 2>&1; then git push
       else git push -u origin "$b"; fi ;;
    4) confirm "Force push '$b'?" && git push --force-with-lease ;;
    *) err "Invalid choice" ;;
  esac
}

# ---------- stash ----------
cmd_stash() {
  header "Stash"
  echo " 1) List stashes"
  echo " 2) Stash changes (incl. untracked)"
  echo " 3) Apply & drop latest (pop)"
  echo " 4) Show contents of a stash"
  local c m s
  c="$(ask "Choice" 1)"
  case "$c" in
    1) git stash list ;;
    2) m="$(ask "Message (optional)")"
       git stash push -u ${m:+-m "$m"} ;;
    3) git stash pop ;;
    4) s="$(ask "Stash" 'stash@{0}')"; git stash show -p "$s" ;;
    *) err "Invalid choice" ;;
  esac
}

# ---------- misc ----------
cmd_amend() {
  header "Amend last commit message"
  git log -1 --pretty=format:'Current: %s%n'
  echo
  warn_if_pushed || return 1
  git commit --amend
}

cmd_blame() {
  local f
  f="$(ask "File path")"
  git blame --date=short -w -C -- "$f"
}

cmd_overview() {
  header "Repository overview"
  echo "${C_BOLD}Root:${C_RESET}     $(git rev-parse --show-toplevel)"
  echo "${C_BOLD}Branch:${C_RESET}   $(current_branch)"
  echo "${C_BOLD}Upstream:${C_RESET} $(git rev-parse --abbrev-ref '@{u}' 2>/dev/null || echo '<none>')"
  echo "${C_BOLD}Commits:${C_RESET}  $(git rev-list --count HEAD 2>/dev/null || echo 0)"
  echo "${C_BOLD}Last tag:${C_RESET} $(git describe --tags --abbrev=0 2>/dev/null || echo '<none>')"
  echo
  git status --short --branch
  echo
  git log -5 --date=short --pretty=format:"$LOG_FMT"; echo
}

show_help() {
  cat <<EOF
${C_BOLD}gitx.sh${C_RESET} - interactive git helper

Run without arguments for the menu, or call a command directly:
  commit [-t type -m msg [-nt task] [-d details]]
  status | overview | log | diff | remote | branches
  config | unstage | sync | stash | amend | blame | help
EOF
}

# ---------- menu ----------
menu() {
  while true; do
    echo
    echo "${C_BOLD}${C_BLUE}gitx${C_RESET} ${C_DIM}— $(basename "$(git rev-parse --show-toplevel)") @ $(current_branch)${C_RESET}"
    echo "  1) Commit                  8) Stash"
    echo "  2) Status                  9) Fetch / Pull / Push"
    echo "  3) Log                    10) Amend last commit message"
    echo "  4) Diff                   11) Blame a file"
    echo "  5) Remote / tracking      12) Overview"
    echo "  6) Branches               13) Config"
    echo "  7) Remove from commit      0) Quit"
    local choice
    read -rp "Select: " choice || exit 0
    case "$choice" in
      1) cmd_commit ;;
      2) cmd_status ;;
      3) cmd_log ;;
      4) cmd_diff ;;
      5) cmd_remote ;;
      6) cmd_branches ;;
      7) cmd_unstage ;;
      8) cmd_stash ;;
      9) cmd_sync ;;
      10) cmd_amend ;;
      11) cmd_blame ;;
      12) cmd_overview ;;
      13) cmd_config ;;
      0|q|Q) exit 0 ;;
      *) err "Invalid choice" ;;
    esac || err "Command failed."
    pause
  done
}

# ---------- entry point ----------
main() {
  case "${1:-}" in
    -h|--help|help) show_help; exit 0 ;;
  esac
  require_repo
  if [[ $# -eq 0 ]]; then
    menu
  fi
  local cmd="$1"; shift
  case "$cmd" in
    commit|status|overview|log|diff|remote|branches|config|unstage|sync|stash|amend|blame)
      "cmd_$cmd" "$@" ;;
    *) err "Unknown command: $cmd"; show_help; exit 1 ;;
  esac
}

main "$@"
