// SPDX-License-Identifier: GPL-3.0-only
// Deploy this run's "github-pages" artifact to GitHub Pages, for site.yml and release.yml (run by actions/github-script).
// Why not actions/deploy-pages: it names every deployment by the commit (GITHUB_SHA), and Pages keeps the first
// deployment of a name. A release tagged on the commit main already published ("Publish the site" right after the
// merge) then "deployed" with success and changed nothing: v0.0.8 on f184a47 left the site on 0.0.7 (2026-12-11).
// Here the name is 40 hex digits made from the commit, the run and the attempt, so every run's site goes live.
// ("<sha>-<run>-<attempt>" was refused with a bare HTTP 500, 2026-12-11: Pages wants a sha-shaped version.) If Pages
// refuses that too, it falls back to the commit, deploy-pages' way.
module.exports = async ({ github, context, core }) => {
  const { owner, repo } = context.repo
  const attempt = process.env.GITHUB_RUN_ATTEMPT || '1'
  const unique = require('crypto').createHash('sha1').update(`${context.sha}-${context.runId}-${attempt}`).digest('hex')

  const { data } = await github.rest.actions.listWorkflowRunArtifacts({
    owner, repo, run_id: context.runId, name: 'github-pages', per_page: 100
  })
  const arts = data.artifacts.filter(a => !a.expired).sort((a, b) => b.id - a.id)
  if (!arts.length) throw new Error('no "github-pages" artifact in this run')
  const art = arts[0]
  core.info(`artifact ${art.id} (${art.size_in_bytes} B), commit ${context.sha}, build version ${unique}`)

  const create = async version => github.request('POST /repos/{owner}/{repo}/pages/deployments', {
    owner, repo, artifact_id: art.id, pages_build_version: version, oidc_token: await core.getIDToken()
  })
  let created
  try {
    created = await create(unique)
  } catch (e) {
    core.warning(`Pages refused build version ${unique} (${e.status}); deploying as ${context.sha}, which Pages ` +
      'ignores if it already has a deployment of this commit')
    created = await create(context.sha)
  }
  const id = created.data.id || created.data.status_url.split('/').pop()
  core.setOutput('page_url', created.data.page_url)
  core.info(`deployment ${id}: ${created.data.page_url}`)

  const failed = ['deployment_failed', 'deployment_content_failed', 'deployment_cancelled', 'deployment_lost',
    'deployment_perms_error']
  const until = Date.now() + 10 * 60 * 1000
  while (Date.now() < until) {
    await new Promise(r => setTimeout(r, 5000))
    let status
    try {
      status = (await github.request('GET /repos/{owner}/{repo}/pages/deployments/{id}', { owner, repo, id })).data.status
    } catch (e) {
      core.warning(`status: ${e.message}`)
      continue
    }
    core.info(`status: ${status}`)
    if (status === 'succeed') return
    if (failed.includes(status)) throw new Error(`Pages deployment ${id}: ${status}`)
  }
  throw new Error(`Pages deployment ${id}: no final status after 10 minutes`)
}
