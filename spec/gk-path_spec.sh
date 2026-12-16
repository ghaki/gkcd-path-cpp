# shellcheck shell=bash
############################################################################
# Tests for scripts/gkcd-path.bash (the gkcd function).
# Requires gkcd-path-expand and gkcd-path-manage to be
# built under build/debug/bin/.

Describe 'gkcd'
  # Point at an isolated test database and put the binaries in PATH.
  setup() {
    export GKCD_DATABASE="$SHELLSPEC_TMPDIR/gkcd-test.db"
    export GKCD_LOG_FILE="$SHELLSPEC_TMPDIR/gkcd-test.log"
    export PATH="$SHELLSPEC_PROJECT_ROOT/build/debug/bin:$PATH"
    rm -f "$GKCD_DATABASE"
    # Initialize the DB schema so gkcd-path-expand can open it read-only.
    gkcd-path-manage pathway list > /dev/null 2>&1
  }

  BeforeEach 'setup'

  # Source the script under test in each example's shell.
  Include scripts/gkcd-path.bash

  Describe '-P path list'
    It 'lists path lookups'
      gkcd-path-manage pathway set ltest -d 'list test' -x /tmp
      When call gkcd -P
      The status should be success
      The output should include 'ltest'
    End
  End

  Describe '-C command list'
    It 'lists expansion commands'
      When call gkcd -C
      The status should be success
      The output should include 'git:top'
    End
  End

  Describe '-M manager pass-through'
    It 'passes remaining args to gkcd-path-manage'
      When call gkcd -M version
      The status should be success
      The output should include '0.'
    End

    It 'passes subcommands with arguments to gkcd-path-manage'
      gkcd -M pathway set mspec -d 'spec entry' -x /tmp
      When call gkcd -M pathway get mspec
      The status should be success
      The output should include 'mspec'
    End

    It 'passes gkcd-path-manage -v via -M'
      When call gkcd -M -v
      The status should be success
      The output should include '0.'
    End

    It 'passes no args to gkcd-path-manage when only -M is given'
      When call gkcd -M
      The status should be failure
      The stderr should include 'Usage:'
    End
  End

  Describe 'argument handling'
    # shellcheck disable=SC2016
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
    It 'passes -h to gkcd-path-expand and succeeds'
      When call gkcd -h
      The status should be success
      The output should include 'Usage:'
    End

    It 'passes --help to gkcd-path-expand and succeeds'
      When call gkcd --help
      The status should be success
      The output should include 'Usage:'
    End

    It 'passes -v to gkcd-path-expand and prints version'
      When call gkcd -v
      The status should be success
      The output should include '0.'
    End

    It 'passes --version to gkcd-path-expand and prints version'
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
      gkcd-path-manage pathway set tst -d 'test' -x /tmp
      When call gkcd tst
      The status should be success
      The output should include '/tmp'
    End

    It 'expands a stored lookup with a trailing slash without double slash'
      gkcd-path-manage pathway set tst2 -d 'test2' -x /tmp/
      When call gkcd tst2
      The status should be success
      The output should include '/tmp'
    End

    It 'expands a stored lookup with a subpath'
      gkcd-path-manage pathway set tst3 -d 'test3' -x /
      When call gkcd tst3/tmp
      The status should be success
      The output should include '/tmp'
    End
  End
End
