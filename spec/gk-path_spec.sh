# shellcheck shell=bash
# Tests for scripts/gk-path.bash (the gkcd function).
# Requires gk-path-calc and gk-path-mgr to be built under build/bin/.

Describe 'gkcd'
  # Point at an isolated test database and put the binaries in PATH.
  setup() {
    export GKCD_PATHS_DB="$SHELLSPEC_TMPDIR/gkcd-test.db"
    export GKCD_LOG_FILE="$SHELLSPEC_TMPDIR/gkcd-test.log"
    export PATH="$SHELLSPEC_PROJECT_ROOT/build/bin:$PATH"
  }

  BeforeEach 'setup'

  # Source the script under test in each example's shell.
  Include scripts/gk-path.bash

  Describe '-M manager pass-through'
    It 'passes remaining args to gk-path-mgr'
      When call gkcd -M version
      The status should be success
      The output should include '0.'
    End

    It 'passes subcommands with arguments to gk-path-mgr'
      gkcd -M lookup set -n mspec -d 'spec entry' -x /tmp
      When call gkcd -M lookup get mspec
      The status should be success
      The output should include 'mspec'
    End

    It 'passes gk-path-mgr -v via -M'
      When call gkcd -M -v
      The status should be success
      The output should include '0.'
    End

    It 'passes no args to gk-path-mgr when only -M is given'
      When call gkcd -M
      The status should be failure
      The stderr should include 'Usage:'
    End
  End

  Describe 'argument handling'
    It 'changes to $HOME with no arguments and prints the directory'
      When call gkcd
      The status should be success
      The output should include '/'
    End

    It 'prints usage to stderr and fails with too many arguments'
      When call gkcd one two
      The status should be failure
      The stderr should include 'Usage:'
    End
  End

  Describe 'pass-through options'
    It 'passes -h to gk-path-calc and succeeds'
      When call gkcd -h
      The status should be success
      The output should include 'Usage:'
    End

    It 'passes --help to gk-path-calc and succeeds'
      When call gkcd --help
      The status should be success
      The output should include 'Usage:'
    End

    It 'passes -v to gk-path-calc and prints version'
      When call gkcd -v
      The status should be success
      The output should include '0.'
    End

    It 'passes --version to gk-path-calc and prints version'
      When call gkcd --version
      The status should be success
      The output should include '0.'
    End
  End

  Describe 'expression expansion'
    It 'changes directory to an absolute path and prints it'
      When call gkcd /tmp
      The status should be success
      The output should include '/tmp'
    End

    It 'prints an error for an unknown lookup'
      When call gkcd no_such_lookup_xyz
      The status should be failure
      The output should equal ''
      The stderr should include 'no such lookup or directory'
    End

    It 'treats bare - as an expression (OLDPWD), not a flag'
      export OLDPWD=/tmp
      When call gkcd -
      The status should be success
      The output should include '/tmp'
    End

    It 'expands a stored lookup and prints the directory'
      gk-path-mgr lookup set -n tst -d 'test' -x /tmp
      When call gkcd tst
      The status should be success
      The output should include '/tmp'
    End

    It 'expands a stored lookup with a trailing slash without double slash'
      gk-path-mgr lookup set -n tst2 -d 'test2' -x /tmp/
      When call gkcd tst2
      The status should be success
      The output should include '/tmp'
    End

    It 'expands a stored lookup with a subpath'
      gk-path-mgr lookup set -n tst3 -d 'test3' -x /
      When call gkcd tst3/tmp
      The status should be success
      The output should include '/tmp'
    End
  End
End
