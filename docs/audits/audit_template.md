# [Audit Title]

> **Template guidance:** Replace bracketed prompts with audit-specific
> information. Remove unused guidance before publication. Mark a section or
> subsection **Not applicable (N/A)** only with a brief explanation. This is
> an initial reusable template and may be refined through experience; it is
> not, by itself, an approved engineering standard.

## 1. Document Information

| Field | Value |
|---|---|
| Title | [Audit title] |
| Audit type | [Documentation / architecture / implementation / security / validation / other] |
| Date | [YYYY-MM-DD or date range] |
| Repository | [Repository name and URL, if applicable] |
| Branch and commit | [Branch; commit hash; use “not applicable” when no repository revision applies] |
| Auditor | [Name or role] |
| Document status | [Draft / In review / Reviewed / Superseded / other; do not imply approval without evidence] |
| Related documents | [Paths, versions, dates and relationship; or N/A with reason] |

### Status and authority

[State whether this is an observation report, proposal, approved specification,
or another document type. Identify who can review or approve it. Do not treat
recommendations as approved decisions.]

## 2. Purpose

[Describe why the audit is being performed, the question it addresses, and its
intended audience. Distinguish an audit objective from a desired outcome or
implementation request.]

## 3. Scope

### Included areas

- [Repositories, products, components, documents, platforms, languages,
  versions, workflows or other areas included]
- [Relevant time period or revision]

### Excluded areas

- [Areas not inspected and reason]
- [Generated artifacts, external systems, unavailable environments or other
  exclusions]

### Scope boundaries

[Clarify relevant distinctions, such as current implementation versus intended
design, source versus generated material, or host validation versus target
validation.]

## 4. Audit Methodology

[Describe how evidence was gathered, how claims were checked, and any sampling
or prioritization. Identify tools or procedures when relevant, including their
versions if material. Do not list an activity as performed unless it was
performed.]

### Evidence classification

Use these labels consistently:

- **Verified fact:** Directly supported by inspected source, configuration,
  output, test result or other identifiable evidence.
- **Observation:** A directly observed condition, without claiming its cause or
  intent.
- **Inference:** An interpretation derived from evidence; state its rationale
  and uncertainty.
- **Unknown:** Information that could not be established from available
  evidence.
- **Future consideration:** A possible direction or recommendation, not a
  current capability or approved decision.

Separate facts from interpretation and recommendations in findings and
summaries. Cite evidence precisely enough for another reviewer to locate it.

## 5. Executive Summary

[Summarize the audited scope, overall result, material risks or strengths,
important limitations, and the most consequential findings. Avoid adding claims
that are not supported in the detailed sections.]

### Finding counts

| Severity | Count |
|---|---:|
| Critical | [#] |
| High | [#] |
| Medium | [#] |
| Low | [#] |
| Informational | [#] |

## 6. Existing State and Observations

[Describe the state observed within scope. Organize by relevant subsystem,
document, capability, platform, workflow or other useful grouping. Include
implementation status where relevant: implemented, partial, experimental,
planned, unsupported, or unknown. Do not infer implementation from names,
comments, plans or empty placeholders.]

| Area | Observed responsibility/state | Evidence reference | Confidence or limitation |
|---|---|---|---|
| [Area] | [Observed fact or clearly labelled inference] | [Evidence ID/path] | [Confidence, uncertainty or N/A] |

## 7. Findings

### Finding index

Assign unique, stable IDs meaningful to this audit type, for example
`DOC-01`, `ARCH-01`, `IMPL-01`, `TEST-01`, `SEC-01` or `OPS-01`. Do not reuse
an ID within the audit. Keep IDs stable when editing the report; use related
finding references rather than duplicating the same underlying issue.

| ID | Title | Category | Severity | Status |
|---|---|---|---|---|
| [TYPE-01] | [Short finding title] | [Category] | [Critical / High / Medium / Low / Informational] | [Open / Accepted / Resolved / Deferred / Rejected] |

### Individual finding

Copy this block once for each finding.

#### [TYPE-##] — [Finding title]

| Field | Details |
|---|---|
| Category | [Documentation / architecture / implementation / build / testing / operations / other] |
| Severity | [Critical / High / Medium / Low / Informational] |
| Status | [Open / Accepted / Resolved / Deferred / Rejected] |
| Location | [Repository-relative path, URL, symbol, section, line range, version, or N/A with reason] |

**Observation**
[State what was observed. Label facts, observations, inferences, unknowns and
future considerations explicitly where needed.]

**Evidence**
- [Evidence ID, path or link, exact location, and what it establishes]
- [For execution claims, cite the specific run/log/result and its scope]

**Expected state** *(where applicable)*
[State the expectation and its authority: approved requirement, documented
contract, standard, or proposed expectation. If none is established, say so.]

**Actual state**
[State what the evidence demonstrates. Do not substitute intended behavior or
documentation claims for implementation evidence.]

**Impact**
[Explain user, safety, reliability, compatibility, maintainability, delivery
or other consequences. Distinguish confirmed impact from potential impact.]

**Recommendation**
[Propose a proportionate correction or decision. Label it as a recommendation;
do not imply it is approved or implemented.]

**Verification criteria**
[Define observable evidence that would demonstrate resolution. Include
appropriate validation method and scope; do not prescribe irrelevant tests.]

**Related findings**
[Finding IDs and relationship, or “None”. Avoid duplicating one root cause.]

## 8. Validation and Test Evidence

Record evidence separately for each validation activity. Source presence,
registration, execution and a passing result are different claims.

| Activity | Evidence status | Evidence reference | What it establishes | What it does not establish |
|---|---|---|---|---|
| Test source exists | [Verified / Not verified / N/A] | [Path or evidence ID] | [Test code is present and its apparent scope] | [Execution or passing status unless independently evidenced] |
| Test registration/configuration | [Verified / Not verified / N/A] | [Build/test configuration path] | [Whether the test is configured for a runner] | [That the runner executed it] |
| Test execution | [Verified / Not verified / N/A] | [Run ID, date, command, CI link or log path] | [That this execution occurred] | [Pass status unless the result is present] |
| Passing test result | [Verified / Not verified / N/A] | [Result/log path] | [The reported result for the stated run and scope] | [Behavior outside the test's actual assertions/environment] |
| Build verification | [Verified / Not verified / N/A] | [Build/run evidence] | [Compilation or packaging for the stated configuration] | [Runtime correctness or other configurations] |
| Simulation | [Verified / Not verified / N/A] | [Simulator, scenario and result] | [Behavior in the stated simulation model] | [Physical behavior not represented by the model] |
| Hardware-in-the-loop testing | [Verified / Not verified / N/A] | [Setup, hardware, software versions and result] | [Behavior with the documented real-time hardware loop] | [Uncovered hardware/configurations/scenarios] |
| Physical hardware validation | [Verified / Not verified / N/A] | [Device, setup, procedure and result] | [Behavior under the stated physical conditions] | [Unobserved conditions, environments or devices] |

If logs or results are unavailable, record **execution not verified** rather
than inferring it from a test target, source file, badge, or prior narrative.
For N/A entries, briefly explain why that validation method does not apply.

## 9. Recommendations and Remediation

Recommendations are not approved decisions or completed changes unless their
status and authority are explicitly recorded.

| Priority | Recommendation | Related finding(s) | Owner | Target date | Decision/status |
|---|---|---|---|---|---|
| [Priority] | [Action or decision requested] | [IDs] | [Owner / TBD] | [Date / TBD] | [Proposed / Accepted / Deferred / Rejected / Implemented / Verified] |

### Proposed, implemented and verified changes

| Change | Classification | Evidence / approval reference |
|---|---|---|
| [Change] | [Proposed / Approved / Implemented / Verified] | [Decision, change record, commit, test result, or N/A] |

Do not treat an implementation as verified solely because it was proposed,
approved, merged or documented. Cite the applicable evidence.

## 10. Limitations and Assumptions

### Limitations

- [Unavailable files, systems, tools, environments or access]
- [Uninspected areas and effect on conclusions]

### Assumptions

- [Assumption and why it was necessary]
- [How the conclusion would change if it is false]

### Unknown information

- [Question that available evidence could not answer]
- [Evidence or maintainer input needed]

## 11. Conclusion

[Summarize what can and cannot be concluded from the evidence. State whether
the audit objective was met, partially met or blocked. Do not imply approval,
completion of remediation or broader validation beyond the evidence.]

## 12. Follow-up and Review

| Follow-up | Trigger or due date | Responsible party | Status |
|---|---|---|---|
| [Review finding, obtain decision, gather evidence, or repeat audit] | [Date/event] | [Owner / TBD] | [Status] |

### Review record

| Reviewer | Role | Date | Outcome or comments |
|---|---|---|---|
| [Name/role] | [Reviewer/approver/advisor] | [Date] | [Outcome; distinguish review from approval] |

## 13. Revision History

Preserve historical audit context. When new evidence changes a conclusion,
record a dated revision or create a new audit rather than silently rewriting
the original context. Reference superseded or related audits and explain the
relationship. Do not erase an earlier finding; update its status with evidence
and retain its history.

| Version | Date | Author | Change summary | Review/approval reference |
|---|---|---|---|---|
| [0.1] | [YYYY-MM-DD] | [Name/role] | [Initial draft / change] | [Reference or “Not approved”] |

When referencing prior audits, identify their repository revision, date and
path where available. Recommendations from a prior audit remain recommendations
unless an explicit decision record says otherwise.

## 14. Appendices

### Appendix A — Evidence references

| Evidence ID | Type | Reference/location | Date or revision | Claim supported | Limitations |
|---|---|---|---|---|---|
| [E-01] | [Source / configuration / test log / interview / observation / other] | [Path, URL, symbol, line range or record ID] | [Date/hash/version] | [Specific claim] | [Scope or caveat] |

### Appendix B — Terminology

| Term | Definition used in this audit | Source or note |
|---|---|---|
| [Term] | [Definition] | [Reference or “Audit-specific usage”] |

### Appendix C — Additional material

[Add supporting tables, diagrams, procedures, samples or data necessary to
understand the audit. Mark N/A with a reason when unused.]
