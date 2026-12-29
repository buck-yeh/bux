# How to PR

1. Fork [vcpkg main page](https://github.com/microsoft/vcpkg), named `vcpkg`.
2. ~~~bash
   git clone https://github.com/buck-yeh/vcpkg.git
   cd vcpkg
   ./bootstrap-vcpkg.sh
   ~~~
3. (This is just for me) Copy `.geany` backup into `vcpkg/` so that I can __Project > Recent Projects > {MyPath}/vcpkg/.geany__ to reopen relevant files all in once.
4. Update files in `ports/buck-yeh-bux/`:
   * Zero `SHA512` in `portfile.cmake` intentionally. `REF` needs no change since it always follows "version" in `vcpkg.json`:

   ~~~cmake
   vcpkg_from_github(
       OUT_SOURCE_PATH SOURCE_PATH
       REPO buck-yeh/bux
       REF "${VERSION}"
       SHA512 0
       HEAD_REF main
   )
   ~~~

   * Set "version" in `vcpkg.json` to the tag name of the new [release](https://github.com/buck-yeh/bux/releases)

5. In terminal under the working folder `./vcpkg build buck-yeh-bux` to get the expected error:

   ~~~bash
   Detecting compiler hash for triplet x64-linux...
   -- Downloading https://github.com/buck-yeh/bux/archive/b125e31341660ea76ca51cc5013e52d8d34a1f27.tar.gz -> buck-yeh-bux-b125e31341660ea76ca51cc5013e52d8d34a1f27.tar.gz...
   [DEBUG] To include the environment variables in debug output, pass --debug-env
   [DEBUG] Feature flag 'binarycaching' unset
   [DEBUG] Feature flag 'manifests' = off
   [DEBUG] Feature flag 'compilertracking' unset
   [DEBUG] Feature flag 'registries' unset
   [DEBUG] Feature flag 'versions' unset
   [DEBUG] 28280: popen(curl --fail -L https://github.com/buck-yeh/bux/archive/b125e31341660ea76ca51cc5013e52d8d34a1f27.tar.gz --create-dirs --output /home/buck/Downloads/vcpkg/downloads/buck-yeh-bux-b125e31341660ea76ca51cc5013e52d8d34a1f27.tar.gz.28280.part 2>&1)
   [DEBUG] 28280: cmd_execute_and_stream_data() returned 0 after  5015332 us
   Error: Failed to download from mirror set:
   File does not have the expected hash:
                url : [ https://github.com/buck-yeh/bux/archive/b125e31341660ea76ca51cc5013e52d8d34a1f27.tar.gz ]
          File path : [ /home/buck/Downloads/vcpkg/downloads/buck-yeh-bux-b125e31341660ea76ca51cc5013e52d8d34a1f27.tar.gz.28280.part ]
      Expected hash : [ 00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000 ]
        Actual hash : [ c37fea47076a192161aacacf8694c5b6d487a1c2ebe1fa06acdd9948e42e1b1440d83ebe38f4ae3b86c90cb1aba76f7254cd434ea85e24484a9dacb6944511a9 ]

   ...
   ~~~

   The correct `SHA512` is value of "Actual hash" in the above example output, i.e. `c37fea47076a192161aacacf8694c5b6d487a1c2ebe1fa06acdd9948e42e1b1440d83ebe38f4ae3b86c90cb1aba76f7254cd434ea85e24484a9dacb6944511a9`. Replace `0` with it.

6. Check if there are any conformance issues with:

   ~~~bash
   ./vcpkg format-manifest ports/buck-yeh-bux/vcpkg.json
   ~~~

7. Update "buck-yeh-bux" in `versions/baseline.json`:

   ~~~json
   "buck-yeh-bux": {
     "baseline": "1.6.5",
     "port-version": 0
   },
   ~~~

8. Commit the changes so far but do not push, and issue the following command to get `git-tree` value which is needed by the next action item:

   ~~~bash
   git rev-parse HEAD:ports/buck-yeh-bux
   ~~~

9. Add the new revision on the top of "versions", along with all of previous PR'ed revisions, in `versions/b-/buck-yeh-bux.json`:

   ~~~json
   {
     "versions": [
       {
         "git-tree": "1fd8af12a04b806faa041b8631ac34dc8c535b41",
         "version": "1.6.5",
         "port-version": 0
       },
       ...
     ]
   }
   ~~~

   _p.s._ `1fd8af12a04b806faa041b8631ac34dc8c535b41` is the exact output from **8.**

   _p.s._ Alternatively, `./vcpkg x-add-version buck-yeh-bux` does both **7.** and **9.** after the commit of **8.**

10. Stage, amend, push them all and issue a PR -- In the [forked vcpkg main page](https://github.com/buck-yeh/vcpkg), click **Contribute**, click **Open pull request**
    * Name the title `[buck-yeh-bux] Update to <new-release-tag-name>`
    * Begin the description with the actual release note text.
    * The rest of template is all HTML comments. Uncomment the checklist for updating an existing port, check every box of it, and delete the others, including the checklist for adding a new port and line `END OF PORT UPDATE CHECKLIST (delete this line)`.
    * Done!

11. Fixed subsequently reported errors patiently. The PR will eventually get merged, by AUTHORITY of course.
